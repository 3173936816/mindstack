#ifndef __MINDSTACK_CONTROLLER_HOME_HPP__
#define __MINDSTACK_CONTROLLER_HOME_HPP__

#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_CONTROLLER(home)
{
public:
    MINDSTACK_WEB_DEFINE_HANDLER(index)
    {
        ctx.set_status(::mindstack::core::status_type::ok);
        ctx.set_body("home index");
    }

    MINDSTACK_WEB_DEFINE_HANDLER(healthz)
    {
        ctx.set_status(::mindstack::core::status_type::ok);
        ctx.set_body("health check passed");
    }
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_CONTROLLER_HOME_HPP__
