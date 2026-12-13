#ifndef __MINDSTACK_APP_MIDDLEWARE_DASHBOARD_AUTH_HPP__
#define __MINDSTACK_APP_MIDDLEWARE_DASHBOARD_AUTH_HPP__

#include <string>

#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_MIDDLEWARE(dashboard_auth_middleware)
{
    static const std::string expected = "mindstack";

    std::string token;
    auto header = ctx.get_request().get_field("X-Dashboard-Token");

    if ( header != ctx.get_request().field_end() ) {
        token = header->second;
    } else {
        token = ctx.get_query().value("token", "");
    }

    if ( token != expected ) {
        ctx.set_status(::mindstack::core::status_type::unauthorized);
        ctx.set_json_body(::mindstack::core::json_type{
            {"error", "unauthorized"}});
        return;
    }

    next();
}

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_MIDDLEWARE_DASHBOARD_AUTH_HPP__
