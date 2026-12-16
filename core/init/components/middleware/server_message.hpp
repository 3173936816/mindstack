#ifndef __MINDSTACK_CORE_INIT_COMPONENTS_SERVER_MESSAGE_HPP__
#define __MINDSTACK_CORE_INIT_COMPONENTS_SERVER_MESSAGE_HPP__

#include <string>

#include "mindstack/core/version.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace core
{
namespace init
{

MINDSTACK_WEB_DEFINE_MIDDLEWARE(server_message_middleware)
{
    static const std::string name = "mindstack";
    static const std::string version = mindstack::core::version();

    ctx.get_response().set_field("Server", name + "/" + version);
    ctx.get_response().set_field("X-Server", name);
    ctx.get_response().set_field("X-Server-Version", version);
    ctx.get_response().set_field("X-Powered-By", name);

    next();
};

}   // namespace init
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_INIT_COMPONENTS_SERVER_MESSAGE_HPP__
