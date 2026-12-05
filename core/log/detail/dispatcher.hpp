#ifndef __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__

#include <string>
#include <memory>
#include <unordered_map>
#include <lcy/asio/asio.hpp>
#include <nlohmann/json.hpp>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/logger.hpp"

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

    void load_logger_from_json_config(const std::string& file)
    {
        // TODO
        nlohmann::json json;
    }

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

#endif  // __MINDSTACK_CORE_LOG_DETAIL_DISPATCHER_HPP__