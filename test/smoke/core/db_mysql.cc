#include <string>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/db/mysql/mysql.hpp"

using namespace mindstack::core;
using namespace mindstack::core::db::mysql;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++g_checks;                                                     \
        if ( !(cond) ) {                                                \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": " #cond << std::endl;                       \
        }                                                               \
    } while ( 0 )

template <
    typename Expected,
    typename Actual
>
static void check_eq(const char* file,
    int line, const char* expected_expr,
    const char* actual_expr, const Expected& expected,
    const Actual& actual)
{
    ++g_checks;
    if ( !(expected == actual) ) {
        ++g_failures;
        std::cerr << "FAILED " << file << ":" << line << ": "
                  << expected_expr << " == " << actual_expr << std::endl
                  << "  expected: " << expected << std::endl
                  << "  actual  : " << actual << std::endl;
    }
}

#define CHECK_EQ(expected, actual) \
    check_eq(__FILE__, __LINE__, #expected, #actual, (expected), (actual))

static std::string env_or(const char* name, const std::string& default_value)
{
    const char* value = ::getenv(name);

    if ( value == 0 || value[0] == '\0' ) {
        return default_value;
    }

    return std::string(value);
}

static connection_config base_config(const std::string& database)
{
    connection_config cfg;
    cfg.host = env_or("MINDSTACK_TEST_MYSQL_HOST", "127.0.0.1");
    cfg.port = static_cast<unsigned int>(
        std::strtoul(env_or("MINDSTACK_TEST_MYSQL_PORT", "3306").c_str(),
            0, 10));
    cfg.user = env_or("MINDSTACK_TEST_MYSQL_USER", "root");
    cfg.password = env_or("MINDSTACK_TEST_MYSQL_PASSWORD", "123456");
    cfg.database = database;
    cfg.charset = "utf8mb4";
    cfg.connect_timeout = 5;
    return cfg;
}

static void test_queries(connection& conn)
{
    result res;
    conn.query(
        "SELECT 1 AS one, 'hello' AS text, NULL AS nothing, "
        "CAST(3.25 AS DOUBLE) AS dbl, "
        "CAST(12.34 AS DECIMAL(10,2)) AS dec1, "
        "CAST(18446744073709551615 AS UNSIGNED) AS big", res);

    CHECK_EQ(static_cast<std::size_t>(1), res.get_row_count());
    CHECK_EQ(static_cast<std::size_t>(6), res.get_column_count());

    const result::row_type& row = res.get_rows().front();

    CHECK(res.get_value(row, "one").is_signed_integer());
    CHECK_EQ(1LL, res.get_value(row, "one").as_int64());
    CHECK_EQ(std::string("hello"),
        res.get_value(row, "text").as_string());
    CHECK(res.get_value(row, "nothing").is_null());
    CHECK(res.get_value(row, "dbl").is_real());
    CHECK_EQ(3.25, res.get_value(row, "dbl").as_double());
    CHECK(res.get_value(row, "dec1").is_text());
    CHECK_EQ(std::string("12.34"),
        res.get_value(row, "dec1").as_string());
    CHECK(res.get_value(row, "big").is_unsigned_integer());
    CHECK_EQ(18446744073709551615ULL,
        res.get_value(row, "big").as_uint64());
}

static void test_prepared_statements(connection& conn)
{
    conn.execute(
        "CREATE TABLE users ("
        "id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,"
        "name VARCHAR(100) NOT NULL,"
        "score DOUBLE NOT NULL,"
        "amount DECIMAL(10,2) NOT NULL,"
        "payload VARBINARY(4096) NOT NULL,"
        "note VARCHAR(200) NULL,"
        "big_value BIGINT UNSIGNED NOT NULL,"
        "created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");

    {
        statement::sptr_type stmt = conn.prepare(
            "INSERT INTO users "
            "(name, score, amount, payload, note, big_value) "
            "VALUES (?, ?, ?, ?, ?, ?)");

        std::string payload("bin\0ary data", 11);

        stmt->bind_string("alice").bind_double(95.5)
            .bind_string("12.30").bind_string(payload)
            .bind_null().bind_uint(18446744073709551615ULL);
        stmt->execute();

        CHECK_EQ(1ULL, stmt->get_insert_id());
        CHECK_EQ(1ULL, stmt->get_affected_rows());

        stmt->execute();
        CHECK_EQ(2ULL, stmt->get_insert_id());
        CHECK_EQ(1ULL, stmt->get_affected_rows());

        std::string long_text(1000, 'x');

        stmt->bind_string("bob").bind_double(-3.25)
            .bind_string("0.01").bind_string(long_text)
            .bind_string("note").bind_uint(42);
        stmt->execute();
        CHECK_EQ(3ULL, stmt->get_insert_id());

        stmt->bind_string("\xE4\xBD\xA0\xE5\xA5\xBD\xF0\x9F\x98\x80")
            .bind_double(1.0).bind_string("1.00")
            .bind_string("utf8").bind_null().bind_uint(0);
        stmt->execute();
        CHECK_EQ(4ULL, stmt->get_insert_id());

        stmt->bind_string("only-one");

        bool caught = false;

        try {
            stmt->execute();
        } catch ( const db_error& e ) {
            caught = true;
            CHECK(std::string(e.what()).find("parameter count mismatch")
                != std::string::npos);
        }

        CHECK(caught);
    }

    {
        statement::sptr_type stmt = conn.prepare(
            "SELECT id, name, score, amount, payload, note, big_value "
            "FROM users WHERE id >= ? ORDER BY id");
        stmt->bind_int(0);

        result res;
        stmt->execute_query(res);

        CHECK_EQ(static_cast<std::size_t>(4), res.get_row_count());
        CHECK_EQ(static_cast<std::size_t>(7), res.get_column_count());

        auto row_iter = res.get_rows().begin();

        {
            const result::row_type& row = *row_iter;

            CHECK(res.get_value(row, "id").is_unsigned_integer());
            CHECK_EQ(1ULL, res.get_value(row, "id").as_uint64());
            CHECK_EQ(std::string("alice"),
                res.get_value(row, "name").as_string());
            CHECK_EQ(95.5, res.get_value(row, "score").as_double());
            CHECK_EQ(std::string("12.30"),
                res.get_value(row, "amount").as_string());

            std::string expected("bin\0ary data", 11);
            CHECK_EQ(expected,
                res.get_value(row, "payload").as_string());
            CHECK(res.get_value(row, "note").is_null());
            CHECK_EQ(18446744073709551615ULL,
                res.get_value(row, "big_value").as_uint64());
        }

        ++row_iter;
        ++row_iter;

        {
            const result::row_type& row = *row_iter;

            CHECK_EQ(3ULL, res.get_value(row, "id").as_uint64());
            CHECK_EQ(std::string(1000, 'x'),
                res.get_value(row, "payload").as_string());
            CHECK_EQ(std::string("note"),
                res.get_value(row, "note").as_string());
        }

        ++row_iter;

        {
            const result::row_type& row = *row_iter;
            CHECK_EQ(4ULL, res.get_value(row, "id").as_uint64());
            CHECK_EQ(
                std::string("\xE4\xBD\xA0\xE5\xA5\xBD\xF0\x9F\x98\x80"),
                res.get_value(row, "name").as_string());
        }
    }
}

static void test_updates_and_transactions(connection& conn)
{
    result res;
    conn.query("SELECT payload FROM users WHERE id = 3", res);
    CHECK_EQ(static_cast<std::size_t>(1), res.get_row_count());
    CHECK_EQ(std::string(1000, 'x'),
        res.get_value(res.get_rows().front(), "payload").as_string());

    conn.execute("UPDATE users SET score = 100 WHERE id >= 1");
    CHECK_EQ(4ULL, conn.get_affected_rows());

    {
        statement::sptr_type stmt = conn.prepare(
            "UPDATE users SET name = ? WHERE id = ?");
        stmt->bind_string("dave").bind_int(4);
        stmt->execute();
        CHECK_EQ(1ULL, stmt->get_affected_rows());
    }

    conn.begin_transaction();
    conn.execute("DELETE FROM users");
    conn.rollback();

    conn.query("SELECT COUNT(*) AS cnt FROM users", res);
    CHECK_EQ(4LL,
        res.get_value(res.get_rows().front(), "cnt").as_int64());

    conn.begin_transaction();
    conn.execute("DELETE FROM users WHERE id = 4");
    conn.commit();

    conn.query("SELECT COUNT(*) AS cnt FROM users", res);
    CHECK_EQ(3LL,
        res.get_value(res.get_rows().front(), "cnt").as_int64());

    {
        statement::sptr_type stmt = conn.prepare(
            "SELECT id FROM users WHERE id = ?");
        stmt->bind_int(4);
        stmt->execute_query(res);
        CHECK(res.empty());

        stmt->reset();
        stmt->bind_int(2);
        stmt->execute_query(res);
        CHECK_EQ(static_cast<std::size_t>(1), res.get_row_count());
        CHECK_EQ(2ULL,
            res.get_value(res.get_rows().front(), 0).as_uint64());
    }
}

static void test_errors(connection& conn)
{
    bool caught = false;

    try {
        conn.prepare("SELECT FROM WHERE");
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(e.get_code() != 0U);
        CHECK(!e.get_sqlstate().empty());
    }

    CHECK(caught);

    caught = false;

    try {
        statement::sptr_type dup = conn.prepare(
            "INSERT INTO users "
            "(id, name, score, amount, payload, big_value) "
            "VALUES (?, ?, ?, ?, ?, ?)");
        dup->bind_uint(1).bind_string("dup").bind_double(1)
            .bind_string("1.00").bind_string("x").bind_uint(1);
        dup->execute();
    } catch ( const db_error& e ) {
        caught = true;
        CHECK_EQ(1062U, e.get_code());
        CHECK_EQ(std::string("23000"), e.get_sqlstate());
    }

    CHECK(caught);

    caught = false;

    try {
        result res;
        conn.query("SELECT no_such_column FROM users", res);
    } catch ( const db_error& e ) {
        caught = true;
        CHECK_EQ(1054U, e.get_code());
    }

    CHECK(caught);

    caught = false;

    try {
        conn.execute("DELETE FROM no_such_table");
    } catch ( const db_error& e ) {
        caught = true;
        CHECK_EQ(1146U, e.get_code());
    }

    CHECK(caught);

    caught = false;

    try {
        statement::sptr_type stmt = conn.prepare("SELECT 1");
        stmt->execute();
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(std::string(e.what()).find("execute_query")
            != std::string::npos);
    }

    CHECK(caught);

    statement::sptr_type stmt = conn.prepare("SELECT 1 AS one");
    result res;
    stmt->execute_query(res);
    CHECK_EQ(1LL, res.get_value(res.get_rows().front(), "one").as_int64());
}

static void test_pool(const std::string& database)
{
    connection_config base = base_config(database);
    json_type mysql_cfg = json_type::object();
    mysql_cfg["enable"] = true;
    mysql_cfg["host"] = base.host;
    mysql_cfg["port"] = base.port;
    mysql_cfg["user"] = base.user;
    mysql_cfg["password"] = base.password;
    mysql_cfg["database"] = base.database;
    mysql_cfg["charset"] = base.charset;
    mysql_cfg["connect_timeout"] = base.connect_timeout;
    mysql_cfg["pool_size"] = 2;

    json_type cfg = json_type::object();
    cfg["db"] = json_type::object();
    cfg["db"]["mysql"] = mysql_cfg;

    MINDSTACK_DB_MYSQL_POOL().load_config_from_json(cfg);
    MINDSTACK_DB_MYSQL_POOL().start();

    {
        std::shared_ptr<connection> first =
            MINDSTACK_DB_MYSQL_POOL().acquire();
        std::shared_ptr<connection> second =
            MINDSTACK_DB_MYSQL_POOL().acquire();
        result res;

        first->query("SELECT COUNT(*) AS cnt FROM users", res);
        CHECK_EQ(3LL,
            res.get_value(res.get_rows().front(), "cnt").as_int64());
        second->query("SELECT 1 AS one", res);
        CHECK_EQ(1LL,
            res.get_value(res.get_rows().front(), "one").as_int64());
    }

    {
        std::shared_ptr<connection> reused =
            MINDSTACK_DB_MYSQL_POOL().acquire();
        result res;
        reused->query("SELECT 2 AS two", res);
        CHECK_EQ(2LL,
            res.get_value(res.get_rows().front(), "two").as_int64());
    }

    MINDSTACK_DB_MYSQL_POOL().stop();

    bool caught = false;

    try {
        MINDSTACK_DB_MYSQL_POOL().acquire();
    } catch ( const db_error& ) {
        caught = true;
    }

    CHECK(caught);
}

int main()
{
    std::string database = "mindstack_smoke_" + std::to_string(::getpid());
    bool created = false;

    try {
        {
            connection admin;
            admin.connect(base_config(""));
            admin.execute("DROP DATABASE IF EXISTS " + database);
            admin.execute(
                "CREATE DATABASE " + database
                + " CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci");
            created = true;
        }

        connection conn;
        conn.connect(base_config(database));
        CHECK(conn.is_connected());

        test_queries(conn);
        test_prepared_statements(conn);
        test_updates_and_transactions(conn);
        test_errors(conn);

        conn.close();
        CHECK(!conn.is_connected());

        bool caught = false;

        try {
            connection bad;
            connection_config cfg = base_config(database);
            cfg.password = "wrong-password";
            bad.connect(cfg);
        } catch ( const db_error& e ) {
            caught = true;
            CHECK_EQ(1045U, e.get_code());
            CHECK_EQ(std::string("28000"), e.get_sqlstate());
        }

        CHECK(caught);

        test_pool(database);
    } catch ( const std::exception& e ) {
        ++g_failures;
        std::cerr << "UNEXPECTED EXCEPTION: " << e.what() << std::endl;
    }

    try {
        MINDSTACK_DB_MYSQL_POOL().stop();
    } catch ( ... ) {
    }

    if ( created ) {
        try {
            connection admin;
            admin.connect(base_config(""));
            admin.execute("DROP DATABASE IF EXISTS " + database);
        } catch ( ... ) {
        }
    }

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
