#ifndef __MINDSTACK_APP_MIDDLEWARE_ACCESS_LOG_HPP__
#define __MINDSTACK_APP_MIDDLEWARE_ACCESS_LOG_HPP__

#include <string>

#include "mindstack/core/web/web.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/app/helper/formatter.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_MIDDLEWARE(access_log)
{
    next();

    auto formatter_helper = MINDSTACK_WEB_GET_HELPER(formatter);

    MINDSTACK_LOG_INFO("access")
        << "[ "
        << formatter_helper->http_method_to_string(ctx.get_request().get_method()) << " "
        << ctx.get_request().get_target() << " "
        << formatter_helper->http_version_to_string(ctx.get_request().get_version()) << " "
        << " ]\t[ "
        << formatter_helper->http_status_to_string(ctx.get_response().get_status()) << " "
        << formatter_helper->http_status_to_reason(ctx.get_response().get_status()) << " ]";
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_MIDDLEWARE_ACCESS_LOG_HPP__