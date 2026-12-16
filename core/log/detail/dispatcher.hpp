#ifndef __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__

#include <list>
#include <memory>
#include <string>
#include <stdexcept>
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
    dispatcher() : writter_guard_(log_writter_) {}

public:
    void load_logger_from_json_config(const json_type& cfg)
    {
        if ( !cfg.is_object() || !cfg.contains("log") ) {
            throw std::runtime_error("missing 'log' object");
        }

        const json_type& log = cfg.at("log");

        if ( !log.is_object() ) {
            throw std::runtime_error("'log' must be an object");
        }

        config_ = log;

        formatter_registry_type formatters;
        parse_formatters(config_, formatters);

        sink_registry_type sinks;
        parse_sinks(config_, formatters, sinks);

        std::list<logger::sptr_type> loggers;
        parse_loggers(config_, formatters, sinks, loggers);

        for ( auto& lsptr : loggers ) {
            if ( lsptr ) {
                loggers_[lsptr->get_name()] = lsptr;
            }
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

    void flush()
    {
        lcy::asio::post(log_writter_, [this]() {
            for ( auto& pair : loggers_ ) {
                pair.second->flush();
            }
        });
    }

    void dispatch()
    {
        log_writter_.run();

        for ( auto& pair : loggers_ ) {
            pair.second->flush();
        }
    }

    void stop_dispatch()
    {
        writter_guard_.reset();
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
        const std::string& key, const std::string& context);

    inline formatter::sptr_type resolve_formatter(const json_type& cfg,
        const formatter_registry_type& formatters,
        const std::string& context);

    inline void parse_formatters(const json_type& log,
        formatter_registry_type& out);

    inline void parse_sinks(const json_type& log,
        const formatter_registry_type& formatters, sink_registry_type& out);

    inline void parse_loggers(const json_type& log,
        const formatter_registry_type& formatters,
        const sink_registry_type& sinks, std::list<logger::sptr_type>& out);

private:
    json_type config_;

    std::unordered_map<
        std::string,
        logger::sptr_type
    > loggers_;

    lcy::asio::io_context log_writter_;
    lcy::asio::work_guard writter_guard_;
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

#endif  // __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__
