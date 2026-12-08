#ifndef __MINDSTACK_CORE_LOG_LOG_HPP__
#define __MINDSTACK_CORE_LOG_LOG_HPP__

#include <string>
#include <memory>
#include <fstream>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/detail/level.hpp"
#include "mindstack/core/log/detail/writter.hpp"
#include "mindstack/core/log/detail/dispatcher.hpp"

namespace mindstack
{
namespace core
{
namespace log
{

inline void load_logger_from_json_config(const json_type& cfg)
{
    detail::fetch_dispatcher().load_logger_from_json_config(cfg);
}

#define MINDSTACK_LEVEL_LOG(lv, logger_name)    \
    ::mindstack::core::log::detail::writter((logger_name), (lv), __FILE__, __LINE__)

#define MINDSTACK_LOG_TRACE(logger_name)  \
    MINDSTACK_LEVEL_LOG(::mindstack::core::log::detail::level::trace, logger_name)

#define MINDSTACK_LOG_DEBUG(logger_name)  \
    MINDSTACK_LEVEL_LOG(::mindstack::core::log::detail::level::debug, logger_name)

#define MINDSTACK_LOG_INFO(logger_name)   \
    MINDSTACK_LEVEL_LOG(::mindstack::core::log::detail::level::info, logger_name)

#define MINDSTACK_LOG_WARN(logger_name)   \
    MINDSTACK_LEVEL_LOG(::mindstack::core::log::detail::level::warn, logger_name)

#define MINDSTACK_LOG_ERROR(logger_name)  \
    MINDSTACK_LEVEL_LOG(::mindstack::core::log::detail::level::error, logger_name)

#define MINDSTACK_LOG_FATAL(logger_name)  \
    MINDSTACK_LEVEL_LOG(::mindstack::core::log::detail::level::fatal, logger_name)

}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_LOG_HPP__