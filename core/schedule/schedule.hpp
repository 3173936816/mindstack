#ifndef _MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP_
#define _MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP_

#include "mindstack/core/schedule/detail/scheduler.hpp"

namespace mindstack
{
namespace core
{
namespace schedule
{

/*****************************************************************
 * scheduler
 *****************************************************************/

#define MINDSTACK_SCHEDULE_SCHEDULER() \
    (::mindstack::core::schedule::detail::fetch_scheduler())

/*****************************************************************
 * schedule
 *****************************************************************/

#define MINDSTACK_SCHEDULE_DEFINE(name) \
    class name \
    { \
    public: \
        void operator()() const; \
    }; \
    inline void name::operator()() const

#define MINDSTACK_SCHEDULE_REGISTER_DELAY(delay_ms, task) \
    (MINDSTACK_SCHEDULE_SCHEDULER().add_schedule(delay_ms, task()))

#define MINDSTACK_SCHEDULE_REGISTER_CRON(expression, task) \
    (MINDSTACK_SCHEDULE_SCHEDULER().add_cron(expression, task()))

}   // namespace schedule
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP_
