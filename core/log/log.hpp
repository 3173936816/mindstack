#ifndef _MINDSTACK_CORE_LOG_LOG_HPP_
#define _MINDSTACK_CORE_LOG_LOG_HPP_

#include <spdlog/common.h>

#include "mindstack/core/log/detail/manager.hpp"

#define MINDSTACK_LOG_TRACE(logger_name, ...)                    \
    (::mindstack::log::detail::manager::instance().log(          \
        (logger_name), spdlog::level::trace,                     \
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), \
        __VA_ARGS__))

#define MINDSTACK_LOG_DEBUG(logger_name, ...)                    \
    (::mindstack::log::detail::manager::instance().log(          \
        (logger_name), spdlog::level::debug,                     \
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), \
        __VA_ARGS__))

#define MINDSTACK_LOG_INFO(logger_name, ...)                     \
    (::mindstack::log::detail::manager::instance().log(          \
        (logger_name), spdlog::level::info,                      \
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), \
        __VA_ARGS__))

#define MINDSTACK_LOG_WARN(logger_name, ...)                     \
    (::mindstack::log::detail::manager::instance().log(          \
        (logger_name), spdlog::level::warn,                      \
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), \
        __VA_ARGS__))

#define MINDSTACK_LOG_ERROR(logger_name, ...)                    \
    (::mindstack::log::detail::manager::instance().log(          \
        (logger_name), spdlog::level::err,                       \
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), \
        __VA_ARGS__))

#define MINDSTACK_LOG_CRITICAL(logger_name, ...)                 \
    (::mindstack::log::detail::manager::instance().log(          \
        (logger_name), spdlog::level::critical,                  \
        spdlog::source_loc(__FILE__, __LINE__, SPDLOG_FUNCTION), \
        __VA_ARGS__))

#endif  // _MINDSTACK_CORE_LOG_LOG_HPP_
