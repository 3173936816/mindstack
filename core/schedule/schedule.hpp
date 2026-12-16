#ifndef __MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP__
#define __MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP__

#include "mindstack/core/schedule/detail/schedule_base.hpp"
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
    class name : public ::mindstack::core::schedule::detail::schedule_base \
    { \
    public: \
        void operator()() override; \
    }; \
    inline void name::operator()()

#define MINDSTACK_SCHEDULE_REGISTER_DELAY(delay_ms, task) \
    (MINDSTACK_SCHEDULE_SCHEDULER().add_schedule(delay_ms, task()))

#define MINDSTACK_SCHEDULE_REGISTER_CRON(expression, task) \
    (MINDSTACK_SCHEDULE_SCHEDULER().add_cron(expression, task()))

}   // namespace schedule
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP__
