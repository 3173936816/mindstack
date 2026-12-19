#include "mindstack/core/log/log.hpp"

int main()
{
    mindstack::core::json_type config = mindstack::core::json_type::parse(
        "{"
        "\"log\":{"
        "\"sinks\":{\"console\":{\"type\":\"console\"}},"
        "\"loggers\":{\"root\":{\"level\":\"trace\",\"sinks\":[\"console\"]}}"
        "}"
        "}");

    mindstack::core::log::detail::fetch_dispatcher()
        .load_config_from_json(config);

    mindstack::core::log::detail::fetch_dispatcher().start();

    MINDSTACK_LOG_TRACE("root") << "This is a trace message.";
    MINDSTACK_LOG_DEBUG("root") << "This is a debug message.";
    MINDSTACK_LOG_INFO("root") << "Hello, world!";
    MINDSTACK_LOG_WARN("root") << "This is a warning.";
    MINDSTACK_LOG_ERROR("root") << "This is an error.";
    MINDSTACK_LOG_FATAL("root") << "This is a fatal error.";

    mindstack::core::log::detail::fetch_dispatcher().stop();

    return 0;
}