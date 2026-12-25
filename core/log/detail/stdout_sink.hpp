#ifndef _MINDSTACK_CORE_LOG_DETAIL_STDOUT_SINK_HPP_
#define _MINDSTACK_CORE_LOG_DETAIL_STDOUT_SINK_HPP_

#include <memory>
#include <iostream>

#include "mindstack/core/log/detail/sink_base.hpp"
#include "mindstack/core/log/detail/formatter.hpp"

namespace mindstack
{
namespace log
{
namespace detail
{

class stdout_sink :
    public sink_base
{
public:
    typedef std::shared_ptr<stdout_sink> sptr_type;

public:
    void flush() override
    {
        std::cout << std::flush;
    }

    void log(record::sptr_type r) override
    {
        if ( formatter_ ) {
            std::cout << formatter_->format(r);
        }
    }
};

}   // namespace detail
}   // namespace log
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_LOG_DETAIL_STDOUT_SINK_HPP_