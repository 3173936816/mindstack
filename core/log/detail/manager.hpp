#ifndef _MINDSTACK_CORE_LOG_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_LOG_DETAIL_MANAGER_HPP_

#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <utility>
#include <stdexcept>
#include <unordered_map>

#include <spdlog/spdlog.h>
#include <spdlog/async.h>
#include <spdlog/sinks/sink.h>
#include <spdlog/async_logger.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/config.hpp"

namespace mindstack
{
namespace log
{
namespace detail
{

class manager :
    private noncopyable
{
private:
    manager() {}

public:
    static manager& instance()
    {
        static manager m;
        return m;
    }

    const config& get_config() const
    {
        return config_;
    }

    void load_from_json(const json_type& jconfig)
    {
        std::string reason;
        if ( !load_config_from_json(jconfig, config_, reason) ) {
            throw std::runtime_error(reason);
        }

        if ( !config_.enable_ ) {
            return;
        }

        for ( auto& sink_config : config_.sinks_ ) {
            if ( sinks_.find(sink_config.name_) != sinks_.end() ) {
                throw std::runtime_error(
                    "Duplicate sink name: '" + sink_config.name_ + "'");
            }

            spdlog::sink_ptr sink;

            if ( sink_config.type_ == "console" ) {
                sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            } else if ( sink_config.type_ == "rotating_file" ) {
                sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                    sink_config.file_,
                    sink_config.max_file_size_,
                    sink_config.max_file_count_);
            } else {
                throw std::runtime_error(
                    "Unsupported sink type: '" + sink_config.type_ + "'");
            }

            if ( !sink_config.pattern_.empty() ) {
                sink->set_pattern(sink_config.pattern_);
            }

            sinks_[sink_config.name_] = sink;
        }

        for ( auto& logger_config : config_.loggers_ ) {
            for ( auto& ref : logger_config.sink_refs_ ) {
                if ( sinks_.find(ref) == sinks_.end() ) {
                    throw std::runtime_error(
                        "Unknown sink '" + ref + "' referenced by logger '"
                        + logger_config.name_ + "'");
                }
            }
        }
    }

    void log(const std::string& name,
        spdlog::level::level_enum level, const std::string& message)
    {
        if ( !config_.enable_ ) {
            return;
        }

        auto logger = spdlog::get(name);
        if ( logger ) {
            logger->log(level, message);
        }
    }

    template <typename... Args>
    void log(const std::string& name, spdlog::level::level_enum level,
        spdlog::format_string_t<Args...> fmt, Args&&... args)
    {
        if ( !config_.enable_ ) {
            return;
        }

        auto logger = spdlog::get(name);
        if ( logger ) {
            logger->log(level, fmt, std::forward<Args>(args)...);
        }
    }

    void log(const std::string& name, spdlog::level::level_enum level,
        spdlog::source_loc loc, const std::string& message)
    {
        if ( !config_.enable_ ) {
            return;
        }

        auto logger = spdlog::get(name);
        if ( logger ) {
            logger->log(loc, level, message);
        }
    }

    template <typename... Args>
    void log(const std::string& name, spdlog::level::level_enum level,
        spdlog::source_loc loc, spdlog::format_string_t<Args...> fmt, Args&&... args)
    {
        if ( !config_.enable_ ) {
            return;
        }

        auto logger = spdlog::get(name);
        if ( logger ) {
            logger->log(loc, level, fmt, std::forward<Args>(args)...);
        }
    }

    void start()
    {
        if ( !config_.enable_ ) {
            return;
        }

        // Lazy initialization
        spdlog::init_thread_pool(config_.queue_size_, config_.thread_count_);

        for ( auto& logger_config : config_.loggers_ ) {
            std::vector<spdlog::sink_ptr> logger_sinks;

            for ( auto& ref : logger_config.sink_refs_ ) {
                logger_sinks.push_back(sinks_.at(ref));
            }

            auto logger = std::make_shared<spdlog::async_logger>(
                logger_config.name_,
                logger_sinks.begin(),
                logger_sinks.end(),
                spdlog::thread_pool(),
                spdlog::async_overflow_policy::block);

            logger->set_level(spdlog::level::from_str(logger_config.level_));
            spdlog::register_logger(logger);
        }

        spdlog::flush_every(std::chrono::seconds(config_.flush_interval_sec_));
    }

    void stop()
    {
        if ( !config_.enable_ ) {
            return;
        }

        spdlog::drop_all();
        spdlog::shutdown();
    }

private:
    config config_;

    std::unordered_map<
        std::string,
        spdlog::sink_ptr
    > sinks_;
};

}   // namespace detail
}   // namespace log
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_LOG_DETAIL_MANAGER_HPP_
