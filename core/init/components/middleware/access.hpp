#ifndef __MINDSTACK_CORE_INIT_COMPONENTS_ACCESS_HPP__
#define __MINDSTACK_CORE_INIT_COMPONENTS_ACCESS_HPP__

#include <string>

#include <lcy/asio/steady_timer.hpp>

#include "mindstack/core/types.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace core
{
namespace init
{

MINDSTACK_WEB_DEFINE_MIDDLEWARE(access_middleware)
{
    long long start = lcy::asio::steady_timer::clock::now();

    next();

    long long elapsed = lcy::asio::steady_timer::clock::now() - start;

    MINDSTACK_LOG_INFO("access")
        << "[ "
        << lcy::bytra::http::method_to_string(
            ctx.get_request().get_method()) << " "
        << ctx.get_request().get_target() << " "
        << lcy::bytra::http::version_to_string(
            ctx.get_request().get_version()) << " "
        << "]\t[ "
        << lcy::bytra::http::status_to_string(
            ctx.get_response().get_status()) << " "
        << lcy::bytra::http::status_to_reason(
            ctx.get_response().get_status()) << " ]\t[ "
        << elapsed << " ms ]";
};

}   // namespace init
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_INIT_COMPONENTS_ACCESS_HPP__
