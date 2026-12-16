#ifndef __MINDSTACK_APP_SCHEDULE_LOG_FLUSH_HPP__
#define __MINDSTACK_APP_SCHEDULE_LOG_FLUSH_HPP__

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/schedule/schedule.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_SCHEDULE_DEFINE(log_flush_schedule)
{
    MINDSTACK_LOG_DISPATCHER().flush();
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_SCHEDULE_LOG_FLUSH_HPP__
