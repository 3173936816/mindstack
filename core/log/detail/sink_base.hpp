#ifndef __MINDSTACK_CORE_LOG_DETAIL_SINK_BASE_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_SINK_BASE_HPP__

#include <memory>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/event.hpp"
#include "mindstack/core/log/detail/formatter.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class sink_base :
    private noncopyable
{
public:
    typedef std::shared_ptr<sink_base> sptr_type;

public:
    virtual ~sink_base() {}

    formatter::sptr_type get_formatter() const
    {
        return formatter_;
    }

    void set_formatter(formatter::sptr_type f)
    {
        formatter_ = std::move(f);
    }

    virtual void flush() = 0;
    virtual void log(event::sptr_type esptr) = 0;

protected:
    formatter::sptr_type formatter_;
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_SINK_BASE_HPP__
