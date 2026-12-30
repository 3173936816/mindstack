#ifndef _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_CORS_HPP_
#define _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_CORS_HPP_

#include <string>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/init/web/middleware/detail/cors.hpp"

namespace mindstack
{
namespace init
{

MINDSTACK_WEB_MIDDLEWARE_DEFINE(cors)
{
    std::string origin = detail::cors_get_header(ctx, "Origin");

    if ( origin.empty() ) {
        next();
        return;
    }

    const json_type& cors =
        web::detail::application::instance().get_config().cors_;

    if ( !cors.is_object() || !cors.value("enable", false) ) {
        next();
        return;
    }

    if ( !detail::cors_list_allows(cors, "allow_origins", origin, false) ) {
        if ( ctx.get_request().get_method() == http::method_type::options
                && !detail::cors_get_header(ctx,
                    "Access-Control-Request-Method").empty() ) {
            ctx.set_status(http::status_type::forbidden);
            return;
        }

        next();
        return;
    }

    bool preflight =
        ctx.get_request().get_method() == http::method_type::options
        && !detail::cors_get_header(ctx,
            "Access-Control-Request-Method").empty();

    std::string request_method;
    std::string request_headers;

    if ( preflight ) {
        request_method = detail::cors_get_header(ctx,
            "Access-Control-Request-Method");
        request_headers = detail::cors_get_header(ctx,
            "Access-Control-Request-Headers");

        if ( !detail::cors_list_allows(cors, "allow_methods",
                request_method, true) ) {
            ctx.set_status(http::status_type::forbidden);
            return;
        }

        if ( !request_headers.empty()
                && !detail::cors_headers_allowed(cors, request_headers) ) {
            ctx.set_status(http::status_type::forbidden);
            return;
        }
    }

    bool allow_credentials = cors.value("allow_credentials", false);

    if ( !allow_credentials
            && detail::cors_list_has_wildcard(cors, "allow_origins") ) {
        ctx.get_response().set_field("Access-Control-Allow-Origin", "*");
    } else {
        ctx.get_response().set_field("Access-Control-Allow-Origin", origin);
        ctx.get_response().set_field("Vary", "Origin");
    }

    if ( allow_credentials ) {
        ctx.get_response().set_field(
            "Access-Control-Allow-Credentials", "true");
    }

    if ( preflight ) {
        ctx.get_response().set_field(
            "Access-Control-Allow-Methods", request_method);

        if ( !request_headers.empty() ) {
            ctx.get_response().set_field(
                "Access-Control-Allow-Headers", request_headers);
        }

        long long max_age = 600;
        auto max_age_iter = cors.find("max_age");

        if ( max_age_iter != cors.end()
                && max_age_iter->is_number_integer() ) {
            long long value = max_age_iter->get<long long>();

            if ( value >= 0 ) {
                max_age = value;
            }
        }

        ctx.get_response().set_field(
            "Access-Control-Max-Age", std::to_string(max_age));
        ctx.get_response().remove_fields("Vary");
        ctx.get_response().set_field("Vary",
            "Origin, Access-Control-Request-Method, Access-Control-Request-Headers");

        ctx.set_status(http::status_type::no_content);
        return;
    }

    std::string expose_headers =
        detail::cors_join_list(cors, "expose_headers");

    if ( !expose_headers.empty() && expose_headers != "*" ) {
        ctx.get_response().set_field(
            "Access-Control-Expose-Headers", expose_headers);
    }

    next();
}

MINDSTACK_WEB_MIDDLEWARE_USE(cors, 1)

}   // namespace init
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_WEB_MIDDLEWARE_CORS_HPP_
