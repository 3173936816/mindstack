#include <stdexcept>
#include <string>

#include "mindstack/core/web/web.hpp"

using namespace mindstack::core;
using namespace mindstack::core::web;

static std::string g_log;

MINDSTACK_WEB_DEFINE_MIDDLEWARE(global_middleware)
{
    g_log += "g";
    next();
    g_log += "g";
}

MINDSTACK_WEB_DEFINE_MIDDLEWARE(route_middleware)
{
    g_log += "r";
    next();
    g_log += "r";
}

MINDSTACK_WEB_DEFINE_HANDLER(ping)
{
    g_log += "P";
    ctx.set_json_body(json_type{{"ok", true}});
}

MINDSTACK_WEB_DEFINE_HANDLER(me)
{
    g_log += "M";
}

MINDSTACK_WEB_DEFINE_HANDLER(user)
{
    g_log += "U" + ctx.get_params().value("id", "?");
}

MINDSTACK_WEB_DEFINE_HANDLER(boom)
{
    throw std::runtime_error("boom");
}

MINDSTACK_WEB_DEFINE_SERVICE(counter_service)
{
public:
    int value = 7;
};

MINDSTACK_WEB_DEFINE_HELPER(view_helper)
{
public:
    int value = 9;
};

static bool run(method_type method, const std::string& target,
    response_type& response)
{
    request_type request;
    request.set_method(method);
    request.set_target(target);

    return MINDSTACK_WEB_RUN(request, response);
}

int main()
{
    MINDSTACK_WEB_APP().load_config_from_json(
        json_type{{"web", json_type::object()}});

    MINDSTACK_WEB_USE(global_middleware);

    MINDSTACK_WEB_ROUTE(method_type::get, "/ping", ping);
    MINDSTACK_WEB_ROUTE(method_type::get, "/users/me", me);
    MINDSTACK_WEB_ROUTE(method_type::get, "/users/:id", user,
        route_middleware);
    MINDSTACK_WEB_ROUTE(method_type::get, "/boom", boom);

    MINDSTACK_WEB_REGISTER_SERVICE(counter_service);
    MINDSTACK_WEB_REGISTER_HELPER(view_helper);

    auto service = MINDSTACK_WEB_GET_SERVICE(counter_service);
    auto helper = MINDSTACK_WEB_GET_HELPER(view_helper);

    if ( !service || service->value != 7 ) {
        return 1;
    }

    if ( !helper || helper->value != 9 ) {
        return 2;
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::get, "/ping/", response) ) {
            return 3;
        }

        if ( g_log != "gPg" ) {
            return 4;
        }

        if ( response.get_status() != status_type::ok ) {
            return 5;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::get, "/users/me/", response) ) {
            return 6;
        }

        if ( g_log != "gMg" ) {
            return 7;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::get, "/users/42/", response) ) {
            return 8;
        }

        if ( g_log != "grU42rg" ) {
            return 9;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( run(method_type::get, "/missing", response) ) {
            return 10;
        }

        if ( g_log != "gg" ) {
            return 11;
        }

        if ( response.get_status() != status_type::not_found ) {
            return 12;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( run(method_type::get, "/boom", response) ) {
            return 13;
        }

        if ( response.get_status() != status_type::internal_server_error ) {
            return 14;
        }

        if ( g_log != "g" ) {
            return 15;
        }
    }

    return 0;
}
