#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <unistd.h>

#include "test.hpp"
#include "mindstack/core/db/redis/redis.hpp"
#include "mindstack/core/db/redis/detail/config.hpp"
#include "mindstack/core/db/redis/detail/reply.hpp"
#include "mindstack/core/db/redis/detail/connection.hpp"
#include "mindstack/core/db/redis/detail/connection_pool.hpp"

namespace
{

bool load_redis_config(const mindstack::json_type& json,
    mindstack::db::redis::detail::config& config, std::string& reason)
{
    return mindstack::db::redis::detail::load_config_from_json(
        json, config, reason);
}

bool redis_config_fails(const std::string& text)
{
    mindstack::json_type json = mindstack::test::json_parse(text);
    mindstack::db::redis::detail::config config;
    std::string reason;
    return !load_redis_config(json, config, reason) && !reason.empty();
}

mindstack::json_type disabled_redis_config()
{
    return mindstack::test::json_parse(
        "{\"db\":{\"redis\":{\"enable\":false}}}");
}

bool redis_available()
{
    mindstack::db::redis::detail::config cfg;
    cfg.enable_ = true;
    cfg.host_ = "127.0.0.1";
    cfg.port_ = 6379;
    cfg.username_ = "";
    cfg.password_ = "";
    cfg.database_ = 0;
    cfg.connect_timeout_ = 1;
    cfg.timeout_ = 1;
    cfg.pool_size_ = 1;

    try {
        mindstack::db::redis::detail::connection conn(cfg);
        return conn.is_valid();
    } catch ( ... ) {
        return false;
    }
}

}

TEST_CASE(db_redis_config)
{
    mindstack::json_type default_json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"),
        default_json));

    mindstack::db::redis::detail::config config;
    std::string reason;
    TEST_ASSERT(load_redis_config(default_json, config, reason));
    TEST_ASSERT(!config.enable_);
    TEST_ASSERT_EQ(config.host_, std::string("127.0.0.1"));
    TEST_ASSERT_EQ(config.port_, std::size_t(6379));
    TEST_ASSERT_EQ(config.username_, std::string());
    TEST_ASSERT_EQ(config.password_, std::string());
    TEST_ASSERT_EQ(config.database_, std::size_t(0));
    TEST_ASSERT_EQ(config.connect_timeout_, std::size_t(5));
    TEST_ASSERT_EQ(config.timeout_, std::size_t(5));
    TEST_ASSERT_EQ(config.pool_size_, std::size_t(4));

    mindstack::json_type minimal = mindstack::test::json_parse(
        "{\"db\":{\"redis\":{}}}");
    mindstack::db::redis::detail::config defaults;
    TEST_ASSERT(load_redis_config(minimal, defaults, reason));
    TEST_ASSERT(!defaults.enable_);
    TEST_ASSERT_EQ(defaults.host_, std::string("127.0.0.1"));
    TEST_ASSERT_EQ(defaults.port_, std::size_t(6379));
    TEST_ASSERT_EQ(defaults.username_, std::string());
    TEST_ASSERT_EQ(defaults.password_, std::string());
    TEST_ASSERT_EQ(defaults.database_, std::size_t(0));
    TEST_ASSERT_EQ(defaults.connect_timeout_, std::size_t(5));
    TEST_ASSERT_EQ(defaults.timeout_, std::size_t(5));
    TEST_ASSERT_EQ(defaults.pool_size_, std::size_t(4));

    mindstack::json_type custom = mindstack::test::json_parse(
        "{\"db\":{\"redis\":{\"enable\":true,\"host\":\"redis.local\","
        "\"port\":6380,\"username\":\"u\",\"password\":\"p\","
        "\"database\":3,\"connect_timeout\":7,\"timeout\":8,"
        "\"pool_size\":6}}}");
    TEST_ASSERT(load_redis_config(custom, config, reason));
    TEST_ASSERT(config.enable_);
    TEST_ASSERT_EQ(config.host_, std::string("redis.local"));
    TEST_ASSERT_EQ(config.port_, std::size_t(6380));
    TEST_ASSERT_EQ(config.username_, std::string("u"));
    TEST_ASSERT_EQ(config.password_, std::string("p"));
    TEST_ASSERT_EQ(config.database_, std::size_t(3));
    TEST_ASSERT_EQ(config.connect_timeout_, std::size_t(7));
    TEST_ASSERT_EQ(config.timeout_, std::size_t(8));
    TEST_ASSERT_EQ(config.pool_size_, std::size_t(6));

    TEST_ASSERT(redis_config_fails("1"));
    TEST_ASSERT(redis_config_fails("{}"));
    TEST_ASSERT(redis_config_fails("{\"db\":1}"));
    TEST_ASSERT(redis_config_fails("{\"db\":{}}"));
    TEST_ASSERT(redis_config_fails("{\"db\":{\"redis\":1}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"enable\":1}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"host\":1}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"port\":0}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"port\":65536}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"port\":\"6379\"}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"username\":1}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"password\":1}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"database\":-1}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"database\":\"0\"}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"connect_timeout\":0}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"connect_timeout\":\"5\"}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"timeout\":0}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"timeout\":\"5\"}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"pool_size\":0}}}"));
    TEST_ASSERT(redis_config_fails(
        "{\"db\":{\"redis\":{\"pool_size\":\"4\"}}}"));
}

TEST_CASE(db_redis_reply_default)
{
    mindstack::db::redis::detail::reply empty;
    TEST_ASSERT(!empty.valid());
    TEST_ASSERT(!empty.is_error());
    TEST_ASSERT(empty.is_nil());
    TEST_ASSERT(!empty.is_string());
    TEST_ASSERT(!empty.is_integer());
    TEST_ASSERT(!empty.is_array());
    TEST_ASSERT_EQ(empty.get_string(), std::string());
    TEST_ASSERT_EQ(empty.size(), std::size_t(0));
    TEST_ASSERT(empty.get_element(0) == 0);
    TEST_ASSERT(empty.native_handle() == 0);
    TEST_ASSERT_THROW(empty.get_int(), std::runtime_error);

    mindstack::db::redis::detail::reply moved(std::move(empty));
    TEST_ASSERT(!moved.valid());
    mindstack::db::redis::detail::reply assigned;
    assigned = std::move(moved);
    TEST_ASSERT(!assigned.valid());
    assigned.reset();
    TEST_ASSERT(assigned.release() == 0);
}

TEST_CASE(db_redis_manager_disabled)
{
    mindstack::db::redis::detail::manager& manager =
        mindstack::db::redis::detail::manager::instance();

    TEST_ASSERT_THROW(
        manager.load_from_json(mindstack::test::json_parse("1")),
        std::runtime_error);

    TEST_ASSERT_NO_THROW(
        manager.load_from_json(disabled_redis_config()));
    TEST_ASSERT(!manager.get_config().enable_);
    TEST_ASSERT_THROW(manager.acquire(), std::runtime_error);
    TEST_ASSERT_THROW(MINDSTACK_REDIS_ACQUIRE(), std::runtime_error);
    TEST_ASSERT_NO_THROW(manager.start());
    TEST_ASSERT_NO_THROW(manager.stop());
}

TEST_CASE(db_redis_connection_failure)
{
    mindstack::db::redis::detail::config cfg;
    cfg.enable_ = true;
    cfg.host_ = "127.0.0.1";
    cfg.port_ = 1;
    cfg.username_ = "";
    cfg.password_ = "";
    cfg.database_ = 0;
    cfg.connect_timeout_ = 1;
    cfg.timeout_ = 1;
    cfg.pool_size_ = 2;

    TEST_ASSERT_THROW(
        mindstack::db::redis::detail::connection conn(cfg),
        std::runtime_error);

    {
        mindstack::db::redis::detail::connection_pool pool(cfg);
        TEST_ASSERT_THROW(pool.acquire(), std::runtime_error);
        TEST_ASSERT_THROW(pool.start(), std::runtime_error);
        TEST_ASSERT_NO_THROW(pool.stop());
    }

    mindstack::db::redis::detail::manager& manager =
        mindstack::db::redis::detail::manager::instance();
    manager.load_from_json(mindstack::test::json_parse(
        "{\"db\":{\"redis\":{\"enable\":true,\"host\":\"127.0.0.1\","
        "\"port\":1,\"username\":\"\",\"password\":\"\","
        "\"database\":0,\"connect_timeout\":1,\"timeout\":1,"
        "\"pool_size\":1}}}"));
    TEST_ASSERT_THROW(manager.start(), std::runtime_error);
    TEST_ASSERT_THROW(manager.acquire(), std::runtime_error);
    TEST_ASSERT_NO_THROW(manager.stop());
    manager.load_from_json(disabled_redis_config());
}

TEST_CASE(db_redis_integration)
{
    if ( !redis_available() ) {
        return;
    }

    mindstack::db::redis::detail::config cfg;
    cfg.enable_ = true;
    cfg.host_ = "127.0.0.1";
    cfg.port_ = 6379;
    cfg.username_ = "";
    cfg.password_ = "";
    cfg.database_ = 0;
    cfg.connect_timeout_ = 2;
    cfg.timeout_ = 2;
    cfg.pool_size_ = 2;

    mindstack::db::redis::detail::connection_pool pool(cfg);
    pool.start();

    std::string key = "mindstack:test:" + std::to_string(::getpid());
    std::string missing = key + ":missing";

    {
        auto conn = pool.acquire();
        TEST_ASSERT(conn->is_valid());

        auto ping = conn->command({"PING"});
        TEST_ASSERT(!ping.is_error());
        TEST_ASSERT(ping.is_string());
        TEST_ASSERT_EQ(ping.get_string(), std::string("PONG"));

        auto set_reply = conn->command({"SET", key, "hello"});
        TEST_ASSERT(!set_reply.is_error());
        TEST_ASSERT_EQ(set_reply.get_string(), std::string("OK"));

        auto get_reply = conn->command({"GET", key});
        TEST_ASSERT(get_reply.is_string());
        TEST_ASSERT_EQ(get_reply.get_string(), std::string("hello"));

        auto format_reply = conn->command("GET %s", key.c_str());
        TEST_ASSERT_EQ(format_reply.get_string(), std::string("hello"));

        auto missing_reply = conn->command({"GET", missing});
        TEST_ASSERT(missing_reply.is_nil());
        TEST_ASSERT_EQ(missing_reply.get_string(), std::string());

        auto set_number = conn->command({"SET", key + ":num", "10"});
        TEST_ASSERT(!set_number.is_error());
        auto incr_reply = conn->command({"INCR", key + ":num"});
        TEST_ASSERT(incr_reply.is_integer());
        TEST_ASSERT_EQ(incr_reply.get_int(), 11LL);
        TEST_ASSERT_THROW(incr_reply.get_string(), std::runtime_error);

        auto mget = conn->command({"MGET", key, missing});
        TEST_ASSERT(mget.is_array());
        TEST_ASSERT_EQ(mget.size(), std::size_t(2));
        TEST_ASSERT(mget.get_element(0) != 0);
        TEST_ASSERT_EQ(std::string(mget.get_element(0)->str,
            mget.get_element(0)->len), std::string("hello"));
        TEST_ASSERT(mget.get_element(1) != 0);
        TEST_ASSERT(mget.get_element(1)->type == REDIS_REPLY_NIL);
        TEST_ASSERT(mget.get_element(2) == 0);

        auto wrong_type = conn->command({"INCR", key});
        TEST_ASSERT(wrong_type.is_error());
        TEST_ASSERT(!wrong_type.get_string().empty());

        TEST_ASSERT_THROW(
            conn->command(std::vector<std::string>()),
            std::runtime_error);
        TEST_ASSERT(conn->reset());
    }

    {
        mindstack::db::redis::detail::config small_cfg = cfg;
        small_cfg.pool_size_ = 1;
        mindstack::db::redis::detail::connection_pool small_pool(small_cfg);
        small_pool.start();
        auto first = small_pool.acquire();
        std::atomic<int> got(0);
        std::thread waiter([&]() {
            auto second = small_pool.acquire();
            got = 1;
            second.reset();
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        TEST_ASSERT_EQ(got.load(), 0);
        first.reset();
        waiter.join();
        TEST_ASSERT_EQ(got.load(), 1);
        small_pool.stop();
    }

    {
        auto conn = pool.acquire();
        auto del_reply = conn->command(
            {"DEL", key, key + ":num"});
        TEST_ASSERT(del_reply.is_integer());
        TEST_ASSERT_EQ(del_reply.get_int(), 2LL);
    }

    pool.stop();

    mindstack::db::redis::detail::manager& manager =
        mindstack::db::redis::detail::manager::instance();
    manager.load_from_json(mindstack::test::json_parse(
        "{\"db\":{\"redis\":{\"enable\":true,\"host\":\"127.0.0.1\","
        "\"port\":6379,\"username\":\"\",\"password\":\"\","
        "\"database\":0,\"connect_timeout\":2,\"timeout\":2,"
        "\"pool_size\":1}}}"));
    manager.start();
    {
        auto conn = MINDSTACK_REDIS_ACQUIRE();
        auto reply = conn->command({"PING"});
        TEST_ASSERT_EQ(reply.get_string(), std::string("PONG"));
        conn->command({"DEL", missing});
    }
    manager.stop();
    manager.load_from_json(disabled_redis_config());
}
