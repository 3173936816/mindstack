#ifndef _MINDSTACK_CORE_SCHEDULE_DETAIL_CRON_TASK_BASE_HPP_
#define _MINDSTACK_CORE_SCHEDULE_DETAIL_CRON_TASK_BASE_HPP_

#include <memory>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace schedule
{
namespace detail
{

class cron_task_base :
    private noncopyable
{
public:
    virtual ~cron_task_base() {}
    virtual const char* name() = 0;
    virtual void operator()() const = 0;
};

}   // namespace detail
}   // namespace schedule
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_SCHEDULE_DETAIL_CRON_TASK_BASE_HPP_
