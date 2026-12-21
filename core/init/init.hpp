#ifndef _MINDSTACK_CORE_INIT_INIT_HPP_
#define _MINDSTACK_CORE_INIT_INIT_HPP_

#include <memory>

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/schedule/schedule.hpp"
#include "mindstack/core/init/components/middleware/cors.hpp"
#include "mindstack/core/init/components/middleware/access.hpp"
#include "mindstack/core/init/components/middleware/server_message.hpp"

namespace mindstack
{
namespace core
{
namespace init
{

inline void load_core_middlewares()
{
    MINDSTACK_WEB_USE(server_message_middleware);
    MINDSTACK_WEB_USE(access_middleware);
    MINDSTACK_WEB_USE(cors_middleware);
}

}   // namespace init
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_INIT_HPP_
