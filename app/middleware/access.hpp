#ifndef __MINDSTACK_APP_MIDDLEWARE_ACCESS_HPP__
#define __MINDSTACK_APP_MIDDLEWARE_ACCESS_HPP__

#include <chrono>
#include <string>

#include "mindstack/core/web/web.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/app/helper/formatter.hpp"
#include "mindstack/app/service/dashboard_service.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_MIDDLEWARE(access_middleware)
{
    MINDSTACK_WEB_GET_SERVICE(dashboard_service)->record_request(ctx);

    auto start = std::chrono::steady_clock::now();

    next();

    long long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    auto formatter = MINDSTACK_WEB_GET_HELPER(formatter_helper);
    MINDSTACK_LOG_INFO("access")
        << "[ "
        << formatter->http_method_to_string(ctx.get_request().get_method()) << " "
        << ctx.get_request().get_target() << " "
        << formatter->http_version_to_string(ctx.get_request().get_version()) << " "
        << " ]\t[ "
        << formatter->http_status_to_string(ctx.get_response().get_status()) << " "
        << formatter->http_status_to_reason(ctx.get_response().get_status()) << " ]\t[ "
        << elapsed << " ms ]";
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_MIDDLEWARE_ACCESS_HPP__