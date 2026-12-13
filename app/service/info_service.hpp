#ifndef __MINDSTACK_APP_SERVICE_INFO_SERVICE_HPP__
#define __MINDSTACK_APP_SERVICE_INFO_SERVICE_HPP__

#include <string>

#include "mindstack/core/web/web.hpp"
#include "mindstack/app/helper/time.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_SERVICE(info_service)
{
public:
    typedef ::mindstack::core::json_type json_type;

    MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(about)
    {
        auto helper = MINDSTACK_WEB_GET_HELPER(time_helper);

        json_type data = json_type::object();
        data["name"] = "MindStack";
        data["version"] = "0.1.0";
        data["greeting"] = "Hello, MindStack!";
        data["time"] = helper->now();

        ctx.render("about.html", data);
    }

    MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(greet, const std::string& name)
    {
        ctx.set_content_type("text/plain; charset=utf-8");
        ctx.set_body("Hello, " + name + "!");
    }
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_SERVICE_INFO_SERVICE_HPP__
