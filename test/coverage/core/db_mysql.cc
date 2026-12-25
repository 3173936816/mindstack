#include <string>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/db/mysql/mysql.hpp"
#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/mysql_util.hpp"

using namespace mindstack::core;
using namespace mindstack::core::db::mysql;
using namespace mindstack::core::db::mysql::detail;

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

#define CHECK_THROW(expr, extype)                                       \
    do {                                                                \
        ++g_checks;                                                     \
        bool caught_ = false;                                           \
        try {                                                           \
            expr;                                                       \
        } catch ( const extype& ) {                                     \
            caught_ = true;                                             \
        } catch ( ... ) {                                               \
        }                                                               \
        if ( !caught_ ) {                                               \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": expected " #extype " from " #expr          \
                      << std::endl;                                     \
        }                                                               \
    } while ( 0 )

static void run_test(const char* name, void (*test)())
{
    int checks_before = g_checks;
    int failures_before = g_failures;

    std::cout << "[ RUN  ] " << name << std::endl << std::flush;
    test();

    int checks = g_checks - checks_before;
    int failures = g_failures - failures_before;

    if ( failures == 0 ) {
        std::cout << "[  OK  ] " << name << " (" << checks << " checks)"
                  << std::endl;
    } else {
        std::cout << "[ FAIL ] " << name << " ("
                  << failures << " of " << checks << " checks failed)"
                  << std::endl;
    }
}

static MYSQL_FIELD make_field(enum enum_field_types type, unsigned int flags)
{
    MYSQL_FIELD field;
    std::memset(&field, 0, sizeof(field));
    field.type = type;
    field.flags = flags;
    return field;
}

static void test_value()
{
    value v;

    CHECK(v.is_null());
    CHECK_EQ(value::null_kind, v.get_kind());
    CHECK_EQ(std::string("NULL"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);
    CHECK_THROW(v.as_uint64(), db_error);
    CHECK_THROW(v.as_double(), db_error);
    CHECK_THROW(v.as_string(), db_error);

    v.set_signed(-5);
    CHECK(v.is_signed_integer());
    CHECK(!v.is_null());
    CHECK_EQ(value::signed_kind, v.get_kind());
    CHECK_EQ(-5LL, v.as_int64());
    CHECK_EQ(std::string("-5"), v.to_string());
    CHECK_THROW(v.as_uint64(), db_error);
    CHECK_THROW(v.as_double(), db_error);
    CHECK_THROW(v.as_string(), db_error);

    v.set_unsigned(42ULL);
    CHECK(v.is_unsigned_integer());
    CHECK_EQ(42ULL, v.as_uint64());
    CHECK_EQ(std::string("42"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);

    v.set_real(3.5);
    CHECK(v.is_real());
    CHECK_EQ(3.5, v.as_double());
    CHECK_EQ(std::string("3.500000"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);

    v.set_text("hello");
    CHECK(v.is_text());
    CHECK_EQ(std::string("hello"), v.as_string());
    CHECK_EQ(std::string("hello"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);

    v.set_null();
    CHECK(v.is_null());
    CHECK_EQ(std::string("NULL"), v.to_string());
}

static void test_result()
{
    result res;

    CHECK(res.empty());
    CHECK_EQ(static_cast<std::size_t>(0), res.get_column_count());
    CHECK_EQ(static_cast<std::size_t>(0), res.get_row_count());
    CHECK(res.get_columns().empty());
    CHECK(res.get_rows().empty());
    CHECK(!res.has_column("id"));
    CHECK_EQ(static_cast<std::size_t>(0), res.find_column_index("id"));

    res.add_column("id");
    res.add_column("name");

    CHECK(res.empty());
    CHECK_EQ(static_cast<std::size_t>(2), res.get_column_count());
    CHECK(res.has_column("id"));
    CHECK(res.has_column("name"));
    CHECK(!res.has_column("missing"));
    CHECK_EQ(static_cast<std::size_t>(0), res.find_column_index("id"));
    CHECK_EQ(static_cast<std::size_t>(1), res.find_column_index("name"));
    CHECK_EQ(static_cast<std::size_t>(2), res.find_column_index("missing"));

    result::row_type row;
    value id;
    id.set_signed(7);
    row.push_back(id);
    value name;
    name.set_text("alice");
    row.push_back(name);
    res.add_row(std::move(row));

    CHECK_EQ(static_cast<std::size_t>(1), res.get_row_count());
    CHECK(!res.empty());

    auto iter = res.get_rows().begin();
    CHECK(iter != res.get_rows().end());
    {
        const result::row_type& first = *iter;
        CHECK_EQ(7LL, res.get_value(first, "id").as_int64());
        CHECK_EQ(7LL, res.get_value(first, 0).as_int64());
        CHECK_EQ(std::string("alice"),
            res.get_value(first, "name").as_string());
        CHECK_EQ(std::string("alice"),
            res.get_value(first, 1).as_string());
    }

    CHECK_THROW(res.get_value(res.get_rows().front(), "missing"),
        db_error);
    CHECK_THROW(res.get_value(res.get_rows().front(), 2), db_error);

    res.clear();
    CHECK(res.empty());
    CHECK_EQ(static_cast<std::size_t>(0), res.get_column_count());
    CHECK_EQ(static_cast<std::size_t>(0), res.get_row_count());
}

static void test_error()
{
    db_error plain("message");
    CHECK_EQ(std::string("message"), std::string(plain.what()));
    CHECK_EQ(0U, plain.get_code());
    CHECK_EQ(std::string(""), plain.get_sqlstate());

    db_error detailed("duplicate", 1062U, "23000");
    CHECK_EQ(std::string("duplicate"), std::string(detailed.what()));
    CHECK_EQ(1062U, detailed.get_code());
    CHECK_EQ(std::string("23000"), detailed.get_sqlstate());

    bool caught = false;
    try {
        throw_db_error("db::test::error", 1045U, "access denied", "28000");
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(std::string(e.what()).find("db::test::error") != std::string::npos);
        CHECK(std::string(e.what()).find("access denied") != std::string::npos);
        CHECK(std::string(e.what()).find("code=1045") != std::string::npos);
        CHECK(std::string(e.what()).find("sqlstate=28000") != std::string::npos);
        CHECK_EQ(1045U, e.get_code());
        CHECK_EQ(std::string("28000"), e.get_sqlstate());
    }
    CHECK(caught);

    caught = false;
    try {
        throw_db_error("db::test::unknown", 0U, 0, 0);
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(std::string(e.what()).find("unknown error") != std::string::npos);
    }
    CHECK(caught);
}

static void test_mysql_util()
{
    CHECK(is_mysql_integer_type(MYSQL_TYPE_TINY));
    CHECK(is_mysql_integer_type(MYSQL_TYPE_SHORT));
    CHECK(is_mysql_integer_type(MYSQL_TYPE_LONG));
    CHECK(is_mysql_integer_type(MYSQL_TYPE_INT24));
    CHECK(is_mysql_integer_type(MYSQL_TYPE_LONGLONG));
    CHECK(is_mysql_integer_type(MYSQL_TYPE_YEAR));
    CHECK(!is_mysql_integer_type(MYSQL_TYPE_FLOAT));
    CHECK(!is_mysql_integer_type(MYSQL_TYPE_DOUBLE));
    CHECK(!is_mysql_integer_type(MYSQL_TYPE_VAR_STRING));

    CHECK(is_mysql_real_type(MYSQL_TYPE_FLOAT));
    CHECK(is_mysql_real_type(MYSQL_TYPE_DOUBLE));
    CHECK(!is_mysql_real_type(MYSQL_TYPE_LONG));
    CHECK(!is_mysql_real_type(MYSQL_TYPE_VAR_STRING));

    value out;

    make_value_from_field(make_field(MYSQL_TYPE_LONG, 0),
        "-42", out);
    CHECK(out.is_signed_integer());
    CHECK_EQ(-42LL, out.as_int64());

    make_value_from_field(
        make_field(MYSQL_TYPE_LONGLONG, UNSIGNED_FLAG),
        "18446744073709551615", out);
    CHECK(out.is_unsigned_integer());
    CHECK_EQ(18446744073709551615ULL, out.as_uint64());

    make_value_from_field(make_field(MYSQL_TYPE_YEAR, UNSIGNED_FLAG),
        "2026", out);
    CHECK(out.is_unsigned_integer());
    CHECK_EQ(2026ULL, out.as_uint64());

    make_value_from_field(make_field(MYSQL_TYPE_DOUBLE, 0),
        "3.25", out);
    CHECK(out.is_real());
    CHECK_EQ(3.25, out.as_double());

    make_value_from_field(make_field(MYSQL_TYPE_FLOAT, 0),
        "1.5", out);
    CHECK(out.is_real());
    CHECK_EQ(1.5, out.as_double());

    make_value_from_field(make_field(MYSQL_TYPE_VAR_STRING, 0),
        "text", out);
    CHECK(out.is_text());
    CHECK_EQ(std::string("text"), out.as_string());

    CHECK_THROW(make_value_from_field(
        make_field(MYSQL_TYPE_LONG, 0), "12x", out), db_error);
    CHECK_THROW(make_value_from_field(
        make_field(MYSQL_TYPE_LONG, 0), "", out), db_error);
    CHECK_THROW(make_value_from_field(
        make_field(MYSQL_TYPE_LONGLONG, UNSIGNED_FLAG), "-1", out),
        db_error);
    CHECK_THROW(make_value_from_field(
        make_field(MYSQL_TYPE_DOUBLE, 0), "abc", out), db_error);
}

static void test_config()
{
    connection_config defaults;
    CHECK(!defaults.enable);
    CHECK_EQ(std::string("127.0.0.1"), defaults.host);
    CHECK_EQ(3306U, defaults.port);
    CHECK_EQ(std::string(""), defaults.user);
    CHECK_EQ(std::string(""), defaults.password);
    CHECK_EQ(std::string(""), defaults.database);
    CHECK_EQ(std::string("utf8mb4"), defaults.charset);
    CHECK_EQ(std::string(""), defaults.unix_socket);
    CHECK_EQ(5U, defaults.connect_timeout);
    CHECK_EQ(static_cast<std::size_t>(4), defaults.pool_size);

    connection_pool& pool = fetch_connection_pool();

    CHECK_THROW(pool.load_config_from_json(json_type::array()),
        std::runtime_error);
    CHECK_THROW(pool.load_config_from_json(
        json_type::parse(R"({"db":1})")), std::runtime_error);
    CHECK_THROW(pool.load_config_from_json(
        json_type::parse(R"({"db":{"mysql":1}})")), std::runtime_error);

    pool.load_config_from_json(json_type::object());
    CHECK(!pool.get_config().enable);
    CHECK_EQ(std::string("127.0.0.1"), pool.get_config().host);

    pool.load_config_from_json(
        json_type::parse(R"({"db":{}})"));
    CHECK(!pool.get_config().enable);

    pool.load_config_from_json(
        json_type::parse(R"({"db":{"mysql":{"enable":false}}})"));
    CHECK(!pool.get_config().enable);

    pool.load_config_from_json(json_type::parse(
        R"({
            "db": {
                "mysql": {
                    "enable": true,
                    "host": "10.0.0.1",
                    "port": 3307,
                    "user": "app",
                    "password": "secret",
                    "database": "test_db",
                    "charset": "utf8mb4",
                    "unix_socket": "/tmp/mysql.sock",
                    "connect_timeout": 3,
                    "pool_size": 6
                }
            }
        })"));

    const connection_config& cfg = pool.get_config();
    CHECK(cfg.enable);
    CHECK_EQ(std::string("10.0.0.1"), cfg.host);
    CHECK_EQ(3307U, cfg.port);
    CHECK_EQ(std::string("app"), cfg.user);
    CHECK_EQ(std::string("secret"), cfg.password);
    CHECK_EQ(std::string("test_db"), cfg.database);
    CHECK_EQ(std::string("utf8mb4"), cfg.charset);
    CHECK_EQ(std::string("/tmp/mysql.sock"), cfg.unix_socket);
    CHECK_EQ(3U, cfg.connect_timeout);
    CHECK_EQ(static_cast<std::size_t>(6), cfg.pool_size);

    const char* invalid_configs[] = {
        R"({"db":{"mysql":{"enable":1}}})",
        R"({"db":{"mysql":{"host":1}}})",
        R"({"db":{"mysql":{"user":1}}})",
        R"({"db":{"mysql":{"password":1}}})",
        R"({"db":{"mysql":{"database":1}}})",
        R"({"db":{"mysql":{"charset":1}}})",
        R"({"db":{"mysql":{"unix_socket":1}}})",
        R"({"db":{"mysql":{"port":"3306"}}})",
        R"({"db":{"mysql":{"port":0}}})",
        R"({"db":{"mysql":{"port":65536}}})",
        R"({"db":{"mysql":{"connect_timeout":"5"}}})",
        R"({"db":{"mysql":{"connect_timeout":0}}})",
        R"({"db":{"mysql":{"pool_size":"4"}}})",
        R"({"db":{"mysql":{"pool_size":0}}})"
    };

    for ( std::size_t i = 0;
            i < sizeof(invalid_configs) / sizeof(invalid_configs[0]);
            ++i ) {
        CHECK_THROW(pool.load_config_from_json(
            json_type::parse(invalid_configs[i])), std::runtime_error);
    }
}

static void test_pool_errors()
{
    connection_pool& pool = fetch_connection_pool();

    pool.load_config_from_json(
        json_type::parse(R"({"db":{"mysql":{"enable":false}}})"));

    pool.start();
    CHECK_THROW(pool.acquire(), db_error);
    pool.stop();
    CHECK_THROW(pool.acquire(), db_error);

    bool caught = false;
    try {
        pool.acquire();
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(std::string(e.what()).find("disabled") != std::string::npos);
    }
    CHECK(caught);

    pool.load_config_from_json(json_type::parse(
        R"({
            "db": {
                "mysql": {
                    "enable": true,
                    "host": "127.0.0.1",
                    "port": 1,
                    "user": "root",
                    "database": "mindstack",
                    "connect_timeout": 1,
                    "pool_size": 2
                }
            }
        })"));

    CHECK_THROW(pool.acquire(), db_error);
    CHECK_THROW(pool.start(), db_error);
    CHECK_THROW(pool.acquire(), db_error);
    pool.stop();
}

static void test_connection_errors()
{
    connection conn;

    CHECK(!conn.is_connected());
    CHECK(conn.get_native_handle() == 0);
    CHECK_EQ(0ULL, conn.get_affected_rows());
    CHECK_EQ(0ULL, conn.get_insert_id());
    conn.close();

    result res;
    CHECK_THROW(conn.query("SELECT 1", res), db_error);
    CHECK_THROW(conn.execute("SELECT 1"), db_error);
    CHECK_THROW(conn.prepare("SELECT 1"), db_error);
    CHECK_THROW(conn.begin_transaction(), db_error);
    CHECK_THROW(conn.commit(), db_error);
    CHECK_THROW(conn.rollback(), db_error);

    CHECK_THROW(statement(0, "SELECT 1"), db_error);

    connection_config cfg;
    cfg.host = "127.0.0.1";
    cfg.port = 1;
    cfg.user = "root";
    cfg.database = "mindstack";
    cfg.connect_timeout = 1;

    bool caught = false;
    try {
        conn.connect(cfg);
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(e.get_code() != 0U);
        CHECK(!std::string(e.what()).empty());
    }
    CHECK(caught);
    CHECK(!conn.is_connected());
    CHECK(conn.get_native_handle() == 0);
}

int main()
{
    run_test("value", test_value);
    run_test("result", test_result);
    run_test("error", test_error);
    run_test("mysql_util", test_mysql_util);
    run_test("config", test_config);
    run_test("pool_errors", test_pool_errors);
    run_test("connection_errors", test_connection_errors);

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
