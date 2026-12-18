#ifndef _MINDSTACK_CORE_INIT_COMPONENTS_ACCESS_HPP_
#define _MINDSTACK_CORE_INIT_COMPONENTS_ACCESS_HPP_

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

    std::string peer;
    auto iter = ctx.get_request().get_field("X-Peer-Addr");

    if ( iter != ctx.get_request().field_end() ) {
        peer = iter->second;
    }

    MINDSTACK_LOG_INFO("access")
        << "[ " << peer << " ]\t[ "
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

#endif  // _MINDSTACK_CORE_INIT_COMPONENTS_ACCESS_HPP_
