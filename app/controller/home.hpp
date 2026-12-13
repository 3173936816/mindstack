#ifndef __MINDSTACK_CONTROLLER_HOME_HPP__
#define __MINDSTACK_CONTROLLER_HOME_HPP__

#include "mindstack/core/web/web.hpp"
#include "mindstack/app/service/dashboard_service.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_CONTROLLER(home_controller)
{
public:
    typedef ::mindstack::core::status_type status_type;

    MINDSTACK_WEB_DEFINE_HANDLER(index)
    {
        ctx.render_file("app/public/index.html");
    }

    MINDSTACK_WEB_DEFINE_HANDLER(healthz)
    {
        ctx.set_status(status_type::ok);
        ctx.set_body("health check passed");
    }

    MINDSTACK_WEB_DEFINE_HANDLER(dashboard)
    {
        MINDSTACK_WEB_GET_SERVICE(dashboard_service)->dashboard(ctx);
    }

    MINDSTACK_WEB_DEFINE_HANDLER(status)
    {
        MINDSTACK_WEB_GET_SERVICE(dashboard_service)->status(ctx);
    }

    MINDSTACK_WEB_DEFINE_HANDLER(greet)
    {
        MINDSTACK_WEB_GET_SERVICE(dashboard_service)->greet(ctx,
            ctx.get_params().value("name", "world"));
    }
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_CONTROLLER_HOME_HPP__
