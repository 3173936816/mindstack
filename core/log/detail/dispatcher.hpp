#ifndef __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__

#include <list>
#include <string>
#include <memory>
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
    logger::sptr_type get_logger(const std::string& name) const
    {
        auto iter = loggers_.find(name);
        if ( iter == loggers_.end() ) {
            return 0;
        }
        return iter->second;
    }

    void add_logger(logger::sptr_type lsptr)
    {
        if ( lsptr ) {
            loggers_[lsptr->get_name()] = lsptr;
        }
    }

    void log(const std::string& name, event::sptr_type esptr)
    {
        auto lsptr = get_logger(name);

        if ( lsptr && esptr ) {
            lcy::asio::post(log_writter_, [lsptr, esptr]() {
                lsptr->log(esptr);
            });
        }
    }

    void log(logger::sptr_type lsptr, event::sptr_type esptr)
    {
        if ( lsptr && esptr ) {
            lcy::asio::post(log_writter_, [lsptr, esptr]() {
                lsptr->log(esptr);
            });
        }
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

    void load_logger_from_json_config(const json_type& cfg)
    {
        if ( !cfg.is_object() || !cfg.contains("log") ) {
            throw std::runtime_error("missing 'log' object");
        }
    
        const json_type& log = cfg.at("log");
    
        if ( !log.is_object() ) {
            throw std::runtime_error("'log' must be an object");
        }
    
        const formatter_registry_type formatters = parse_formatters(log);
        const sink_registry_type sinks = parse_sinks(log, formatters);
        const std::list<logger::sptr_type> loggers =
            parse_loggers(log, formatters, sinks);
    
        for ( auto& lsptr : loggers ) {
            add_logger(lsptr);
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

    static inline std::string require_string(const json_type& cfg,
        const std::string& key, const std::string& context);

    static inline formatter::sptr_type resolve_formatter(
        const json_type& cfg,
        const formatter_registry_type& formatters,
        const std::string& context);

    static inline formatter_registry_type parse_formatters(
        const json_type& log);

    static inline sink_registry_type parse_sinks(
        const json_type& log,
        const formatter_registry_type& formatters);

    static inline std::list<logger::sptr_type> parse_loggers(
        const json_type& log,
        const formatter_registry_type& formatters,
        const sink_registry_type& sinks);

private:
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
