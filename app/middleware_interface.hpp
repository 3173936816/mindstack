#ifndef __MINDSTACK_APP_MIDDLEWARE_INTERFACE_HPP__
#define __MINDSTACK_APP_MIDDLEWARE_INTERFACE_HPP__

#include "mindstack/app/middleware/access_log.hpp"
#include "mindstack/app/middleware/server_message.hpp"

namespace mindstack
{
namespace app
{

inline void load_app_middleware()
{
    MINDSTACK_WEB_USE(server_message_middleware);
    MINDSTACK_WEB_USE(access_log_middleware);
}

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_MIDDLEWARE_INTERFACE_HPP__
