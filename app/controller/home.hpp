#ifndef _MINDSTACK_APP_CONTROLLER_HOME_HPP_
#define _MINDSTACK_APP_CONTROLLER_HOME_HPP_

#include "mindstack/core/web/web.hpp"
#include "mindstack/core/version.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_CONTROLLER_DEFINE(home)
{
public:
    MINDSTACK_WEB_CONTROLLER_HANDLER(index)
    {
        json_type data = json_type::object();
        data["name"] = "mindstack";
        data["version"] = version();

        ctx.render("home.tpl", data);
    }
};

MINDSTACK_WEB_CONTROLLER_REGISTER(http::method_type::get, "/", home::index);

}   // namespace app
}   // namespace mindstack

#endif  // _MINDSTACK_APP_CONTROLLER_HOME_HPP_