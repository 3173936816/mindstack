#ifndef _MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP_
#define _MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP_

#include <list>
#include <memory>
#include <string>
#include <thread>
#include <stdexcept>
#include <functional>
#include <unordered_map>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/logger.hpp"
#include "mindstack/core/log/detail/console_sink.hpp"
#include "mindstack/core/log/detail/rotating_file_sink.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class dispatcher :
    private noncopyable
{
private:
    friend dispatcher& fetch_dispatcher();

    dispatcher() :
        writter_guard_(log_writter_),
        stop_flush_(false),
        flush_interval_(default_flush_interval),
        flush_timer_(log_writter_) {}

public:
    enum { default_flush_interval = 3000 };

    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "log::dispatcher::load_config_from_json : json is not object");
        }

        auto iter = json.find("log");

        if ( iter == json.end() ) {
            throw std::runtime_error(
                "log::dispatcher::load_config_from_json : missing 'log' object");
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "log::dispatcher::load_config_from_json : 'log' must be an object");
        }

        config_ = *iter;

        parse_flush_interval(config_);

        formatter_registry_type formatters;
        parse_formatters(config_, formatters);

        sink_registry_type sinks;
        parse_sinks(config_, formatters, sinks);

        std::list<logger::sptr_type> loggers;
        parse_loggers(config_, formatters, sinks, loggers);

        for ( auto& lsptr : loggers ) {
            loggers_[lsptr->get_name()] = lsptr;
        }
    }

    const json_type& get_config() const
    {
        return config_;
    }

    logger::sptr_type get_logger(const std::string& name) const
    {
        auto iter = loggers_.find(name);
        if ( iter == loggers_.end() ) {
            return 0;
        }
        return iter->second;
    }

    void log(logger::sptr_type lsptr, event::sptr_type esptr)
    {
        if ( lsptr && esptr ) {
            lcy::asio::post(log_writter_, [lsptr, esptr]() {
                lsptr->log(esptr);
            });
        }
    }

    void start()
    {
        if ( thread_.joinable() ) {
            return;
        }

        thread_ = std::thread(std::bind(&dispatcher::dispatch, this));
    }

    void stop()
    {
        stop_dispatch();

        if ( thread_.joinable() ) {
            thread_.join();
        }
    }

    void dispatch()
    {
        arm_flush_timer();

        log_writter_.run();

        for ( auto& pair : loggers_ ) {
            pair.second->flush();
        }
    }

    void stop_dispatch()
    {
        lcy::asio::post(log_writter_, [this]() {
            stop_flush_ = true;
            flush_timer_.cancel();
            writter_guard_.reset();
        });
    }

private:
    void arm_flush_timer()
    {
        flush_timer_.expires_after(flush_interval_);
        flush_timer_.async_wait(std::bind(
            &dispatcher::on_flush_timer, this, std::placeholders::_1));
    }

    void on_flush_timer(const lcy::system::error_code& ec)
    {
        if ( !ec ) {
            for ( auto& pair : loggers_ ) {
                pair.second->flush();
            }

            if ( !stop_flush_ ) {
                arm_flush_timer();
            }
        }
    }

private:
    typedef std::unordered_map<
        std::string,
        formatter::sptr_type
    > formatter_registry_type;

    typedef std::unordered_map<
        std::string,
        sink_base::sptr_type
    > sink_registry_type;

    inline std::string require_string(const json_type& cfg,
        const std::string& key, const std::string& context) const;

    inline formatter::sptr_type resolve_formatter(const json_type& cfg,
        const formatter_registry_type& formatters,
        const std::string& context) const;

    inline void parse_flush_interval(const json_type& log);

    inline void parse_formatters(const json_type& log,
        formatter_registry_type& out) const;

    inline void parse_sinks(const json_type& log,
        const formatter_registry_type& formatters,
        sink_registry_type& out) const;

    inline void parse_loggers(const json_type& log,
        const formatter_registry_type& formatters,
        const sink_registry_type& sinks, std::list<logger::sptr_type>& out) const;

private:
    json_type config_;

    std::unordered_map<
        std::string,
        logger::sptr_type
    > loggers_;

    lcy::asio::io_context log_writter_;
    lcy::asio::work_guard writter_guard_;

    bool stop_flush_;
    long long flush_interval_;
    lcy::asio::steady_timer flush_timer_;
    std::thread thread_;
};

inline dispatcher& fetch_dispatcher()
{
    static dispatcher m;
    return m;
}

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/log/detail/impl/dispatcher.ipp"

#endif  // _MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP_
