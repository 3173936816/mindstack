#ifndef __MINDSTACK_CORE_INIT_INIT_HPP__
#define __MINDSTACK_CORE_INIT_INIT_HPP__

#include <memory>

#include "mindstack/core/init/components/middleware/access.hpp"
#include "mindstack/core/init/components/middleware/server_message.hpp"
#include "mindstack/core/init/components/schedule/log_flush.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/schedule/schedule.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace core
{
namespace init
{

inline void install_core_middlewares()
{
    MINDSTACK_WEB_USE(server_message_middleware);
    MINDSTACK_WEB_USE(access_middleware);
}

inline void install_flush_schedule()
{
    MINDSTACK_SCHEDULE_SCHEDULER().add_cron(
        "*/2 * * * * *", log_flush_schedule());
}

}   // namespace init
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_INIT_INIT_HPP__
