#ifndef __MINDSTACK_CORE_INIT_COMPONENTS_LOG_FLUSH_HPP__
#define __MINDSTACK_CORE_INIT_COMPONENTS_LOG_FLUSH_HPP__

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/schedule/schedule.hpp"

namespace mindstack
{
namespace core
{
namespace init
{

MINDSTACK_SCHEDULE_DEFINE(log_flush_schedule)
{
    MINDSTACK_LOG_DISPATCHER().flush();
};

}   // namespace init
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_INIT_COMPONENTS_LOG_FLUSH_HPP__
