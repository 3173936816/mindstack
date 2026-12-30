#ifndef _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_SERVER_MESSAGE_HPP_
#define _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_SERVER_MESSAGE_HPP_

#include <string>

#include "mindstack/core/version.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace init
{

MINDSTACK_WEB_MIDDLEWARE_DEFINE(server_message)
{
    static const std::string name = "mindstack";
    std::string version_string = mindstack::version();

    ctx.get_response().set_field("X-Server", name);
    ctx.get_response().set_field("X-Powered-By", name);
    ctx.get_response().set_field("Server", name + "/" + version_string);
    ctx.get_response().set_field("X-Server-Version", version_string);

    next();
}

MINDSTACK_WEB_MIDDLEWARE_USE(server_message, 0)

}   // namespace init
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_SERVER_MESSAGE_HPP_
