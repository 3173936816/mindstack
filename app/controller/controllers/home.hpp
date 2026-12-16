#ifndef __MINDSTACK_CONTROLLER_HOME_HPP__
#define __MINDSTACK_CONTROLLER_HOME_HPP__

#include "mindstack/core/json.hpp"
#include "mindstack/core/version.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_CONTROLLER(home_controller)
{
public:
    typedef ::mindstack::core::json_type json_type;
    typedef ::mindstack::core::status_type status_type;

public:
    MINDSTACK_WEB_DEFINE_HANDLER(index)
    {
        json_type data = json_type::object();
        data["name"] = "MindStack";
        data["subtitle"] = "it works.";
        data["version"] = ::mindstack::core::version();

        ctx.render("home.tpl", data);
    }

    MINDSTACK_WEB_DEFINE_HANDLER(healthz)
    {
        ctx.set_status(status_type::ok);
        ctx.set_body("health check passed");
    }
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_CONTROLLER_HOME_HPP__
