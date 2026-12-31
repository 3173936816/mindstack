#include <string>
#include <cstdlib>

#include "test.hpp"
#include "mindstack/core/db/mysql/mysql.hpp"
#include "mindstack/core/db/mysql/detail/config.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"
#include "mindstack/core/db/mysql/detail/connection_pool.hpp"
#include "mindstack/core/db/mysql/detail/stmt.hpp"

namespace
{

bool load_mysql_config(const mindstack::json_type& json,
    mindstack::db::mysql::detail::config& config, std::string& reason)
{
    return mindstack::db::mysql::detail::load_config_from_json(
        json, config, reason);
}

bool mysql_config_fails(const std::string& text)
{
    mindstack::json_type json = mindstack::test::json_parse(text);
    mindstack::db::mysql::detail::config config;
    std::string reason;
    return !load_mysql_config(json, config, reason) && !reason.empty();
}

mindstack::json_type disabled_mysql_config()
{
    return mindstack::test::json_parse(
        "{\"db\":{\"mysql\":{\"enable\":false}}}");
}

}

TEST_CASE(db_mysql_config)
{
    mindstack::json_type default_json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"),
        default_json));

    mindstack::db::mysql::detail::config config;
    std::string reason;
    TEST_ASSERT(load_mysql_config(default_json, config, reason));
    TEST_ASSERT(!config.enable_);
    TEST_ASSERT_EQ(config.host_, std::string("127.0.0.1"));
    TEST_ASSERT_EQ(config.port_, std::size_t(3306));
    TEST_ASSERT_EQ(config.user_, std::string("root"));
    TEST_ASSERT_EQ(config.password_, std::string());
    TEST_ASSERT_EQ(config.database_, std::string("mindstack"));
    TEST_ASSERT_EQ(config.charset_, std::string("utf8mb4"));
    TEST_ASSERT_EQ(config.connect_timeout_, std::size_t(5));
    TEST_ASSERT_EQ(config.pool_size_, std::size_t(4));

    mindstack::json_type minimal = mindstack::test::json_parse(
        "{\"db\":{\"mysql\":{}}}");
    mindstack::db::mysql::detail::config defaults;
    TEST_ASSERT(load_mysql_config(minimal, defaults, reason));
    TEST_ASSERT(!defaults.enable_);
    TEST_ASSERT_EQ(defaults.host_, std::string("127.0.0.1"));
    TEST_ASSERT_EQ(defaults.port_, std::size_t(3306));
    TEST_ASSERT_EQ(defaults.user_, std::string("root"));
    TEST_ASSERT_EQ(defaults.password_, std::string());
    TEST_ASSERT_EQ(defaults.database_, std::string("mindstack"));
    TEST_ASSERT_EQ(defaults.charset_, std::string("utf8mb4"));
    TEST_ASSERT_EQ(defaults.connect_timeout_, std::size_t(5));
    TEST_ASSERT_EQ(defaults.pool_size_, std::size_t(4));

    mindstack::json_type custom = mindstack::test::json_parse(
        "{\"db\":{\"mysql\":{\"enable\":true,\"host\":\"db.local\","
        "\"port\":3307,\"user\":\"u\",\"password\":\"p\","
        "\"database\":\"app\",\"charset\":\"utf8\","
        "\"connect_timeout\":9,\"pool_size\":8}}}");
    TEST_ASSERT(load_mysql_config(custom, config, reason));
    TEST_ASSERT(config.enable_);
    TEST_ASSERT_EQ(config.host_, std::string("db.local"));
    TEST_ASSERT_EQ(config.port_, std::size_t(3307));
    TEST_ASSERT_EQ(config.user_, std::string("u"));
    TEST_ASSERT_EQ(config.password_, std::string("p"));
    TEST_ASSERT_EQ(config.database_, std::string("app"));
    TEST_ASSERT_EQ(config.charset_, std::string("utf8"));
    TEST_ASSERT_EQ(config.connect_timeout_, std::size_t(9));
    TEST_ASSERT_EQ(config.pool_size_, std::size_t(8));

    TEST_ASSERT(mysql_config_fails("1"));
    TEST_ASSERT(mysql_config_fails("{}"));
    TEST_ASSERT(mysql_config_fails("{\"db\":1}"));
    TEST_ASSERT(mysql_config_fails("{\"db\":{}}"));
    TEST_ASSERT(mysql_config_fails("{\"db\":{\"mysql\":1}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"enable\":1}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"host\":1}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"port\":0}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"port\":65536}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"port\":\"3306\"}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"user\":1}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"password\":1}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"database\":1}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"charset\":1}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"connect_timeout\":0}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"connect_timeout\":\"5\"}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"pool_size\":0}}}"));
    TEST_ASSERT(mysql_config_fails(
        "{\"db\":{\"mysql\":{\"pool_size\":\"4\"}}}"));
}

TEST_CASE(db_mysql_manager_disabled)
{
    mindstack::db::mysql::detail::manager& manager =
        mindstack::db::mysql::detail::manager::instance();

    TEST_ASSERT_THROW(
        manager.load_from_json(mindstack::test::json_parse("1")),
        std::runtime_error);

    TEST_ASSERT_NO_THROW(
        manager.load_from_json(disabled_mysql_config()));
    TEST_ASSERT(!manager.get_config().enable_);
    TEST_ASSERT_THROW(manager.acquire(), std::runtime_error);
    TEST_ASSERT_THROW(manager.prepare("SELECT 1"), std::runtime_error);
    TEST_ASSERT_THROW(MINDSTACK_MYSQL_ACQUIRE(), std::runtime_error);
    TEST_ASSERT_NO_THROW(manager.start());
    TEST_ASSERT_NO_THROW(manager.stop());
}

TEST_CASE(db_mysql_connection_failure)
{
    mindstack::db::mysql::detail::config cfg;
    cfg.enable_ = true;
    cfg.host_ = "127.0.0.1";
    cfg.port_ = 1;
    cfg.user_ = "root";
    cfg.password_ = "";
    cfg.database_ = "mindstack";
    cfg.charset_ = "utf8mb4";
    cfg.connect_timeout_ = 1;
    cfg.pool_size_ = 2;

    TEST_ASSERT_THROW(
        mindstack::db::mysql::detail::connection conn(cfg),
        std::runtime_error);

    {
        mindstack::db::mysql::detail::connection_pool pool(cfg);
        TEST_ASSERT_THROW(pool.acquire(), std::runtime_error);
        TEST_ASSERT_THROW(pool.start(), std::runtime_error);
        TEST_ASSERT_NO_THROW(pool.stop());
    }

    mindstack::db::mysql::detail::manager& manager =
        mindstack::db::mysql::detail::manager::instance();
    manager.load_from_json(mindstack::test::json_parse(
        "{\"db\":{\"mysql\":{\"enable\":true,\"host\":\"127.0.0.1\","
        "\"port\":1,\"user\":\"root\",\"password\":\"\","
        "\"database\":\"mindstack\",\"charset\":\"utf8mb4\","
        "\"connect_timeout\":1,\"pool_size\":1}}}"));
    TEST_ASSERT_THROW(manager.start(), std::runtime_error);
    TEST_ASSERT_THROW(manager.acquire(), std::runtime_error);
    TEST_ASSERT_NO_THROW(manager.stop());
    manager.load_from_json(disabled_mysql_config());
}

TEST_CASE(db_mysql_integration)
{
    if ( std::getenv("MINDSTACK_TEST_MYSQL") == 0 ) {
        return;
    }

    const char* host = std::getenv("MINDSTACK_TEST_MYSQL_HOST");
    const char* port = std::getenv("MINDSTACK_TEST_MYSQL_PORT");
    const char* user = std::getenv("MINDSTACK_TEST_MYSQL_USER");
    const char* password = std::getenv("MINDSTACK_TEST_MYSQL_PASSWORD");
    const char* database = std::getenv("MINDSTACK_TEST_MYSQL_DATABASE");

    mindstack::json_type mysql_cfg = {
        {"enable", true},
        {"host", host != 0 ? host : "127.0.0.1"},
        {"port", port != 0 ? std::atoi(port) : 3306},
        {"user", user != 0 ? user : "root"},
        {"password", password != 0 ? password : ""},
        {"database", database != 0 ? database : "mindstack"},
        {"charset", "utf8mb4"},
        {"connect_timeout", 5},
        {"pool_size", 2}
    };
    mindstack::json_type config = {{"db", {{"mysql", mysql_cfg}}}};

    mindstack::db::mysql::detail::manager& manager =
        mindstack::db::mysql::detail::manager::instance();
    manager.load_from_json(config);
    manager.start();

    {
        auto conn = MINDSTACK_MYSQL_ACQUIRE();
        auto ping = conn->prepare("SELECT 1");
        auto rs = ping->execute_query();
        TEST_ASSERT(rs && rs->next());
        TEST_ASSERT_EQ(rs->getInt(1), 1);
    }

    {
        auto stmt = manager.prepare("CREATE TEMPORARY TABLE t_test ("
            "id INT PRIMARY KEY AUTO_INCREMENT, name VARCHAR(32))");
        stmt->execute_update();

        auto insert_stmt = manager.prepare(
            "INSERT INTO t_test (name) VALUES (?)");
        insert_stmt->bind_string("alice");
        TEST_ASSERT_EQ(insert_stmt->execute_update(), 1);
        TEST_ASSERT_EQ(insert_stmt->get_affected_rows(),
            static_cast<unsigned long long>(1));
        TEST_ASSERT(insert_stmt->get_insert_id() > 0);

        auto select_stmt = manager.prepare(
            "SELECT name FROM t_test WHERE id = ?");
        select_stmt->bind_int(1);
        auto rs = select_stmt->execute_query();
        TEST_ASSERT(rs && rs->next());
        TEST_ASSERT_EQ(std::string(rs->getString(1).c_str()),
            std::string("alice"));

        auto update_stmt = manager.prepare(
            "UPDATE t_test SET name = ? WHERE id = ?");
        update_stmt->bind_string("bob").bind_int(1);
        TEST_ASSERT_EQ(update_stmt->execute_update(), 1);

        auto null_stmt = manager.prepare(
            "SELECT name FROM t_test WHERE id = ? AND ? IS NULL");
        null_stmt->bind_int(1).bind_null();
        auto null_rs = null_stmt->execute_query();
        TEST_ASSERT(null_rs && null_rs->next());
    }

    manager.stop();
    manager.load_from_json(disabled_mysql_config());
}
