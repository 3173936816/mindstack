#include "mindstack/core/log/log.hpp"
#include "mindstack/core/log/detail/console_sink.hpp"

int main()
{
    auto csink = std::make_shared<mindstack::core::log::detail::console_sink>();
    csink->set_formatter(std::make_shared<mindstack::core::log::detail::formatter>());

    auto lg = std::make_shared<mindstack::core::log::detail::logger>("root");
    lg->add_sink(csink);

    mindstack::core::log::detail::fetch_dispatcher().add_logger(lg);

    std::thread log_thread([]() {
        mindstack::core::log::detail::fetch_dispatcher().dispatch();
    });

    MINDSTACK_LOG_TRACE("root") << "This is a trace message.";
    MINDSTACK_LOG_DEBUG("root") << "This is a debug message.";
    MINDSTACK_LOG_INFO("root") << "Hello, world!";
    MINDSTACK_LOG_WARN("root") << "This is a warning.";
    MINDSTACK_LOG_ERROR("root") << "This is an error.";
    MINDSTACK_LOG_FATAL("root") << "This is a fatal error.";

    mindstack::core::log::detail::fetch_dispatcher().stop_dispatch();

    log_thread.join();

    return 0;
}