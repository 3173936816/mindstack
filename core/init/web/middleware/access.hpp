#ifndef _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_ACCESS_HPP_
#define _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_ACCESS_HPP_

#include <string>
#include <chrono>

#include "mindstack/core/http/http.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace init
{

MINDSTACK_WEB_MIDDLEWARE_DEFINE(access)
{
    std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();

    next();

    long long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    std::string peer;
    auto iter = ctx.get_request().get_field("X-Peer-Addr");

    if ( iter != ctx.get_request().field_end() ) {
        peer = iter->second;
    }

    MINDSTACK_LOG_INFO("access",
        "[ {} ]\t[ {} {} {} ]\t[ {} {} ]\t[ {} ms ]",
        peer,
        lcy::bytra::http::method_to_string(ctx.get_request().get_method()),
        ctx.get_request().get_target(),
        lcy::bytra::http::version_to_string(ctx.get_request().get_version()),
        lcy::bytra::http::status_to_string(ctx.get_response().get_status()),
        lcy::bytra::http::status_to_reason(ctx.get_response().get_status()),
        elapsed);
}


MINDSTACK_WEB_MIDDLEWARE_USE(access, 2)

}   // namespace init
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_ACCESS_HPP_
