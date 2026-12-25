#include <list>
#include <string>
#include <iostream>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/db/redis/redis.hpp"
#include "mindstack/core/db/redis/detail/error.hpp"

using namespace mindstack::core;
using namespace mindstack::core::db::redis;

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

static void test_value()
{
    value v;

    CHECK(v.is_null());
    CHECK_EQ(value::null_kind, v.get_kind());
    CHECK_EQ(std::string("NULL"), v.to_string());
    CHECK_EQ(static_cast<std::size_t>(0), v.get_element_count());
    CHECK_THROW(v.as_string(), db_error);
    CHECK_THROW(v.as_int64(), db_error);
    CHECK_THROW(v.as_double(), db_error);
    CHECK_THROW(v.as_bool(), db_error);
    CHECK_THROW(v.get_element(0), db_error);

    v.set_string("abc");
    CHECK(v.is_string());
    CHECK(!v.is_status());
    CHECK_EQ(value::string_kind, v.get_kind());
    CHECK_EQ(std::string("abc"), v.as_string());
    CHECK_EQ(std::string("abc"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);

    v.set_status("OK");
    CHECK(v.is_status());
    CHECK(!v.is_string());
    CHECK_EQ(std::string("OK"), v.as_string());
    CHECK_EQ(std::string("OK"), v.to_string());

    v.set_integer(-9);
    CHECK(v.is_integer());
    CHECK_EQ(-9LL, v.as_int64());
    CHECK_EQ(std::string("-9"), v.to_string());
    CHECK_THROW(v.as_string(), db_error);

    v.set_real(2.5);
    CHECK(v.is_real());
    CHECK_EQ(2.5, v.as_double());
    CHECK_EQ(std::string("2.500000"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);

    v.set_boolean(true);
    CHECK(v.is_boolean());
    CHECK(v.as_bool());
    CHECK_EQ(std::string("true"), v.to_string());
    CHECK_THROW(v.as_int64(), db_error);

    v.set_boolean(false);
    CHECK(!v.as_bool());
    CHECK_EQ(std::string("false"), v.to_string());

    value::elements_type elements;
    value first;
    first.set_string("x");
    elements.push_back(first);
    value second;
    second.set_integer(1);
    elements.push_back(second);
    v.set_array(std::move(elements));

    CHECK(v.is_array());
    CHECK_EQ(static_cast<std::size_t>(2), v.get_element_count());
    CHECK_EQ(static_cast<std::size_t>(2), v.get_elements().size());
    CHECK_EQ(std::string("x"), v.get_element(0).as_string());
    CHECK_EQ(1LL, v.get_element(1).as_int64());
    CHECK_EQ(std::string("[x,1]"), v.to_string());
    CHECK_THROW(v.get_element(2), db_error);

    v.set_null();
    CHECK(v.is_null());
    CHECK_EQ(static_cast<std::size_t>(0), v.get_element_count());
    CHECK_EQ(std::string("NULL"), v.to_string());
}

static void test_error()
{
    db_error plain("message");
    CHECK_EQ(std::string("message"), std::string(plain.what()));
    CHECK_EQ(0, plain.get_code());

    db_error detailed("failed", 7);
    CHECK_EQ(std::string("failed"), std::string(detailed.what()));
    CHECK_EQ(7, detailed.get_code());

    bool caught = false;
    try {
        mindstack::core::db::redis::detail::throw_db_error(
            "db::test::error", 5, "connection refused");
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(std::string(e.what()).find("db::test::error") != std::string::npos);
        CHECK(std::string(e.what()).find("connection refused")
            != std::string::npos);
        CHECK(std::string(e.what()).find("code=5") != std::string::npos);
        CHECK_EQ(5, e.get_code());
    }
    CHECK(caught);

    caught = false;
    try {
        mindstack::core::db::redis::detail::throw_db_error(
            "db::test::unknown", 0, 0);
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(std::string(e.what()).find("unknown error") != std::string::npos);
        CHECK(std::string(e.what()).find("code=") == std::string::npos);
    }
    CHECK(caught);
}

static void test_config()
{
    connection_config defaults;
    CHECK(!defaults.enable);
    CHECK_EQ(std::string("127.0.0.1"), defaults.host);
    CHECK_EQ(6379U, defaults.port);
    CHECK_EQ(std::string(""), defaults.username);
    CHECK_EQ(std::string(""), defaults.password);
    CHECK_EQ(0U, defaults.database);
    CHECK_EQ(5U, defaults.connect_timeout);
    CHECK_EQ(5U, defaults.timeout);
    CHECK_EQ(static_cast<std::size_t>(4), defaults.pool_size);

    connection_pool& pool = mindstack::core::db::redis::detail::
        fetch_connection_pool();

    CHECK_THROW(pool.load_config_from_json(json_type::array()),
        std::runtime_error);
    CHECK_THROW(pool.load_config_from_json(
        json_type::parse(R"({"db":1})")), std::runtime_error);
    CHECK_THROW(pool.load_config_from_json(
        json_type::parse(R"({"db":{"redis":1}})")), std::runtime_error);

    pool.load_config_from_json(json_type::object());
    CHECK(!pool.get_config().enable);
    CHECK_EQ(std::string("127.0.0.1"), pool.get_config().host);

    pool.load_config_from_json(
        json_type::parse(R"({"db":{}})"));
    CHECK(!pool.get_config().enable);

    pool.load_config_from_json(
        json_type::parse(R"({"db":{"redis":{"enable":false}}})"));
    CHECK(!pool.get_config().enable);

    pool.load_config_from_json(json_type::parse(
        R"({
            "db": {
                "redis": {
                    "enable": true,
                    "host": "10.0.0.2",
                    "port": 6380,
                    "username": "app",
                    "password": "secret",
                    "database": 3,
                    "connect_timeout": 2,
                    "timeout": 4,
                    "pool_size": 5
                }
            }
        })"));

    const connection_config& cfg = pool.get_config();
    CHECK(cfg.enable);
    CHECK_EQ(std::string("10.0.0.2"), cfg.host);
    CHECK_EQ(6380U, cfg.port);
    CHECK_EQ(std::string("app"), cfg.username);
    CHECK_EQ(std::string("secret"), cfg.password);
    CHECK_EQ(3U, cfg.database);
    CHECK_EQ(2U, cfg.connect_timeout);
    CHECK_EQ(4U, cfg.timeout);
    CHECK_EQ(static_cast<std::size_t>(5), cfg.pool_size);

    const char* invalid_configs[] = {
        R"({"db":{"redis":{"enable":1}}})",
        R"({"db":{"redis":{"host":1}}})",
        R"({"db":{"redis":{"username":1}}})",
        R"({"db":{"redis":{"password":1}}})",
        R"({"db":{"redis":{"port":"6379"}}})",
        R"({"db":{"redis":{"port":0}}})",
        R"({"db":{"redis":{"port":65536}}})",
        R"({"db":{"redis":{"database":"0"}}})",
        R"({"db":{"redis":{"database":-1}}})",
        R"({"db":{"redis":{"database":4294967296}}})",
        R"({"db":{"redis":{"connect_timeout":"5"}}})",
        R"({"db":{"redis":{"connect_timeout":0}}})",
        R"({"db":{"redis":{"connect_timeout":4294967296}}})",
        R"({"db":{"redis":{"timeout":"5"}}})",
        R"({"db":{"redis":{"timeout":-1}}})",
        R"({"db":{"redis":{"timeout":4294967296}}})",
        R"({"db":{"redis":{"pool_size":"4"}}})",
        R"({"db":{"redis":{"pool_size":0}}})"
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
    connection_pool& pool = mindstack::core::db::redis::detail::
        fetch_connection_pool();

    pool.load_config_from_json(
        json_type::parse(R"({"db":{"redis":{"enable":false}}})"));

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
                "redis": {
                    "enable": true,
                    "host": "127.0.0.1",
                    "port": 1,
                    "connect_timeout": 1,
                    "timeout": 1,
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
    conn.close();

    value reply;
    CHECK_THROW(conn.command({"PING"}, reply), db_error);
    CHECK_THROW(conn.command(std::list<std::string>(), reply), db_error);

    connection_config cfg;
    cfg.host = "127.0.0.1";
    cfg.port = 1;
    cfg.connect_timeout = 1;
    cfg.timeout = 1;

    bool caught = false;
    try {
        conn.connect(cfg);
    } catch ( const db_error& e ) {
        caught = true;
        CHECK(e.get_code() != 0);
        CHECK(std::string(e.what()).find("db::redis::connection::connect")
            != std::string::npos);
    }
    CHECK(caught);
    CHECK(!conn.is_connected());
    CHECK(conn.get_native_handle() == 0);
}

int main()
{
    run_test("value", test_value);
    run_test("error", test_error);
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
