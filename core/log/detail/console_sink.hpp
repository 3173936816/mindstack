#ifndef __MINDSTACK_CORE_LOG_DETAIL_CONSOLE_SINK_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_CONSOLE_SINK_HPP__

#include <mutex>
#include <memory>
#include <string>
#include <iostream>

#include "mindstack/core/log/detail/sink_base.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class console_sink :
    public sink_base
{
public:
    typedef std::shared_ptr<console_sink> sptr_type;

public:
    void flush() override
    {
        std::cout << std::flush;
    }

    void log(event::sptr_type esptr) override
    {
        if ( formatter_ ) {
            std::cout << formatter_->format(esptr);
        }
    }
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_CONSOLE_SINK_HPP__
