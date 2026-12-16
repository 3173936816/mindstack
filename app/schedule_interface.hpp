#ifndef __MINDSTACK_APP_SCHEDULE_INTERFACE_HPP__
#define __MINDSTACK_APP_SCHEDULE_INTERFACE_HPP__

#include "mindstack/app/schedule/log_flush.hpp"

namespace mindstack
{
namespace app
{

inline void load_app_schedule()
{
    MINDSTACK_SCHEDULE_REGISTER_CRON("*/2 * * * * *", log_flush_schedule);
}

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_SCHEDULE_INTERFACE_HPP__