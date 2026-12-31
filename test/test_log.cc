#include <string>

#include "test.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/log/detail/config.hpp"
#include "mindstack/core/log/detail/manager.hpp"

namespace
{

mindstack::json_type disabled_log_config()
{
    mindstack::json_type sinks = mindstack::json_type::array();
    mindstack::json_type loggers = mindstack::json_type::array();
    mindstack::json_type log_cfg = {
        {"enable", false},
        {"sinks", sinks},
        {"loggers", loggers}
    };
    return mindstack::json_type{{"log", log_cfg}};
}

bool load_log_config(const mindstack::json_type& json,
    mindstack::log::detail::config& config, std::string& reason)
{
    return mindstack::log::detail::load_config_from_json(
        json, config, reason);
}

bool log_config_fails(const std::string& text)
{
    mindstack::json_type json = mindstack::test::json_parse(text);
    mindstack::log::detail::config config;
    std::string reason;
    return !load_log_config(json, config, reason) && !reason.empty();
}

}

TEST_CASE(log_config_valid_and_default)
{
    mindstack::json_type json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"), json));

    mindstack::log::detail::config config;
    std::string reason;
    TEST_ASSERT(load_log_config(json, config, reason));
    TEST_ASSERT(config.enable_);
    TEST_ASSERT_EQ(config.queue_size_, std::size_t(8192));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(1));
    TEST_ASSERT_EQ(config.flush_interval_sec_, std::size_t(3));
    TEST_ASSERT_EQ(config.sinks_.size(), std::size_t(2));
    TEST_ASSERT_EQ(config.loggers_.size(), std::size_t(2));
    TEST_ASSERT_EQ(config.sinks_[0].name_, std::string("console"));
    TEST_ASSERT_EQ(config.sinks_[0].type_, std::string("console"));
    TEST_ASSERT_EQ(config.sinks_[1].name_, std::string("file"));
    TEST_ASSERT_EQ(config.sinks_[1].type_, std::string("rotating_file"));
    TEST_ASSERT_EQ(config.sinks_[1].file_,
        std::string("logs/mindstack.log"));
    TEST_ASSERT_EQ(config.sinks_[1].max_file_count_, std::size_t(8));
    TEST_ASSERT_EQ(config.sinks_[1].max_file_size_, std::size_t(10485760));
    TEST_ASSERT_EQ(config.loggers_[0].name_, std::string("root"));
    TEST_ASSERT_EQ(config.loggers_[0].sink_refs_.size(), std::size_t(2));

    mindstack::json_type minimal = mindstack::test::json_parse(
        "{\"log\":{\"sinks\":[],\"loggers\":[]}}");
    mindstack::log::detail::config defaults;
    TEST_ASSERT(load_log_config(minimal, defaults, reason));
    TEST_ASSERT(defaults.enable_);
    TEST_ASSERT_EQ(defaults.queue_size_, std::size_t(8192));
    TEST_ASSERT_EQ(defaults.thread_count_, std::size_t(1));
    TEST_ASSERT_EQ(defaults.flush_interval_sec_, std::size_t(3));

    mindstack::json_type rotating_defaults = mindstack::test::json_parse(
        "{\"log\":{\"sinks\":[{\"name\":\"f\",\"type\":\"rotating_file\","
        "\"file\":\"x.log\"}],\"loggers\":[{\"name\":\"l\","
        "\"sink_refs\":[\"f\"]}]}}");
    mindstack::log::detail::config file_defaults;
    TEST_ASSERT(load_log_config(rotating_defaults, file_defaults, reason));
    TEST_ASSERT_EQ(file_defaults.sinks_[0].max_file_size_,
        std::size_t(1048576 * 10));
    TEST_ASSERT_EQ(file_defaults.sinks_[0].max_file_count_,
        std::size_t(3));
    TEST_ASSERT_EQ(file_defaults.loggers_[0].level_, std::string("info"));
}

TEST_CASE(log_config_invalid)
{
    TEST_ASSERT(log_config_fails("1"));
    TEST_ASSERT(log_config_fails("{}"));
    TEST_ASSERT(log_config_fails("{\"log\":1}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"enable\":\"yes\",\"sinks\":[],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"queue_size\":\"big\",\"sinks\":[],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"thread_count\":[],\"sinks\":[],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"flush_interval_sec\":{},\"sinks\":[],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails("{\"log\":{\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":{},\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[1],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"type\":\"console\"}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":1,\"type\":\"console\"}],"
        "\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\"}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\",\"type\":1}],"
        "\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\",\"type\":\"console\","
        "\"pattern\":1}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\","
        "\"type\":\"rotating_file\"}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\","
        "\"type\":\"rotating_file\",\"file\":1}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\","
        "\"type\":\"rotating_file\",\"file\":\"x\","
        "\"max_file_size\":\"s\"}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[{\"name\":\"a\","
        "\"type\":\"rotating_file\",\"file\":\"x\","
        "\"max_file_count\":[]}],\"loggers\":[]}}"));
    TEST_ASSERT(log_config_fails("{\"log\":{\"sinks\":[]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":{}}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[1]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[{\"sink_refs\":[]}]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[{\"name\":1,"
        "\"sink_refs\":[]}]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[{\"name\":\"l\","
        "\"level\":1,\"sink_refs\":[]}]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[{\"name\":\"l\"}]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[{\"name\":\"l\","
        "\"sink_refs\":{}}]}}"));
    TEST_ASSERT(log_config_fails(
        "{\"log\":{\"sinks\":[],\"loggers\":[{\"name\":\"l\","
        "\"sink_refs\":[1]}]}}"));
}

TEST_CASE(log_manager_config_errors_and_disabled)
{
    mindstack::log::detail::manager& manager =
        mindstack::log::detail::manager::instance();

    TEST_ASSERT_THROW(
        manager.load_from_json(mindstack::test::json_parse("1")),
        std::runtime_error);

    mindstack::json_type duplicate = mindstack::test::json_parse(
        "{\"log\":{\"enable\":true,\"sinks\":["
        "{\"name\":\"dup_sink\",\"type\":\"console\"},"
        "{\"name\":\"dup_sink\",\"type\":\"console\"}],"
        "\"loggers\":[]}}");
    TEST_ASSERT_THROW(manager.load_from_json(duplicate),
        std::runtime_error);

    mindstack::json_type unknown_type = mindstack::test::json_parse(
        "{\"log\":{\"enable\":true,\"sinks\":["
        "{\"name\":\"bad_type\",\"type\":\"unknown\"}],"
        "\"loggers\":[]}}");
    TEST_ASSERT_THROW(manager.load_from_json(unknown_type),
        std::runtime_error);

    mindstack::json_type unknown_ref = mindstack::test::json_parse(
        "{\"log\":{\"enable\":true,\"sinks\":["
        "{\"name\":\"ref_sink\",\"type\":\"console\"}],"
        "\"loggers\":[{\"name\":\"l\",\"sink_refs\":[\"missing\"]}]}}");
    TEST_ASSERT_THROW(manager.load_from_json(unknown_ref),
        std::runtime_error);

    mindstack::json_type disabled = disabled_log_config();
    TEST_ASSERT_NO_THROW(manager.load_from_json(disabled));
    TEST_ASSERT(!manager.get_config().enable_);

    manager.start();
    manager.log("no_logger", spdlog::level::info, "plain");
    manager.log("no_logger", spdlog::level::info, "fmt {}", 1);
    manager.log("no_logger", spdlog::level::info,
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), "loc");
    manager.log("no_logger", spdlog::level::info,
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION),
        "loc fmt {}", 1);
    MINDSTACK_LOG_INFO("no_logger", "disabled macro {}", 1);
    manager.stop();
}

TEST_CASE(log_manager_lifecycle)
{
    mindstack::log::detail::manager& manager =
        mindstack::log::detail::manager::instance();

    std::string file = mindstack::test::temp_path("mindstack_test.log");
    mindstack::json_type sink = {
        {"name", "test_file_sink"},
        {"type", "rotating_file"},
        {"file", file},
        {"max_file_size", 1024 * 1024},
        {"max_file_count", 2},
        {"pattern", "[%l] %v"}
    };
    mindstack::json_type logger = {
        {"name", "test_logger"},
        {"level", "info"},
        {"sink_refs", mindstack::json_type::array({"test_file_sink"})}
    };
    mindstack::json_type sinks = mindstack::json_type::array({sink});
    mindstack::json_type loggers = mindstack::json_type::array({logger});
    mindstack::json_type log_cfg = {
        {"enable", true},
        {"queue_size", 4096},
        {"thread_count", 1},
        {"flush_interval_sec", 1},
        {"sinks", sinks},
        {"loggers", loggers}
    };
    mindstack::json_type config = {{"log", log_cfg}};

    TEST_ASSERT_NO_THROW(manager.load_from_json(config));
    TEST_ASSERT(manager.get_config().enable_);
    TEST_ASSERT_NO_THROW(manager.start());
    MINDSTACK_LOG_INFO("test_logger", "hello log {}", 42);
    manager.stop();

    std::string content = mindstack::test::read_text_file(file);
    TEST_ASSERT(content.find("hello log 42") != std::string::npos);

    manager.load_from_json(disabled_log_config());
    manager.start();
    MINDSTACK_LOG_INFO("test_logger", "should not write");
    manager.stop();
}
