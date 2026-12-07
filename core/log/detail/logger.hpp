#ifndef __MINDSTACK_CORE_LOG_DETAIL_LOGGER_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_LOGGER_HPP__

#include <list>
#include <string>
#include <memory>
#include <sstream>
#include <utility>
#include <iostream>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/level.hpp"
#include "mindstack/core/log/detail/event.hpp"
#include "mindstack/core/log/detail/formatter.hpp"
#include "mindstack/core/log/detail/sink_base.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class logger :
    private noncopyable
{
public:
    typedef std::shared_ptr<logger> sptr_type;

public:
    explicit logger(std::string name, level lv = level::info) :
        name_(std::move(name)), level_(lv),
        default_formatter_(std::make_shared<formatter>()) {}

    const std::string& get_name() const
    {
        return name_;
    }

    level get_level() const
    {
        return level_;
    }

    void set_level(level lv)
    {
        level_ = lv;
    }

    bool should_log(level lv) const
    {
        return lv >= level_;
    }

    void add_sink(sink_base::sptr_type sink)
    {
        if ( sink ) {
            if ( !sink->get_formatter() ) {
                sink->set_formatter(default_formatter_);
            }
            sinks_.push_back(std::move(sink));
        }
    }

    void remove_sink(sink_base::sptr_type sink)
    {
        sinks_.remove(sink);
    }

    void clear_sinks()
    {
        sinks_.clear();
    }

    void log(event::sptr_type esptr)
    {
        if ( !esptr || !should_log(esptr->get_level()) ) {
            return;
        }

        for ( auto& sink : sinks_ ) {
            try {
                sink->log(esptr);
            } catch ( const std::exception& e ) {
                std::cerr << "logger '" << name_
                    << "' sink threw exception : "
                    << e.what() << std::endl;
            } catch ( ... ) {
                std::cerr << "logger '" << name_
                    << "' sink threw unknown exception"
                    << std::endl;
            }
        }
    }

    void flush()
    {
        for ( auto& sink : sinks_ ) {
            sink->flush();
        }
    }

private:
    std::string name_;
    level level_;
    formatter::sptr_type default_formatter_;
    std::list<sink_base::sptr_type> sinks_;
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_LOGGER_HPP__
