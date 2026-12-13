#include <atomic>
#include <chrono>
#include <cstring>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <thread>

#include <croncpp.h>

#include "mindstack/core/web/web.hpp"

using namespace mindstack::core;
using namespace mindstack::core::web;

static std::string g_log;
static std::atomic<int> g_timer_seq(0);

MINDSTACK_WEB_DEFINE_SCHEDULE(timer_first)
{
    if ( g_timer_seq.load() == 0 ) {
        g_timer_seq.store(1);
    }
};

MINDSTACK_WEB_DEFINE_SCHEDULE(timer_second)
{
    if ( g_timer_seq.load() == 1 ) {
        g_timer_seq.store(2);
    }
};

MINDSTACK_WEB_DEFINE_SCHEDULE(cron_noop)
{
};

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

MINDSTACK_WEB_DEFINE_CONTROLLER(test_controller)
{
public:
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

    MINDSTACK_WEB_DEFINE_HANDLER(validated)
    {
        static const json_type schema = json_type::parse(
            "{"
            "\"type\":\"object\","
            "\"required\":[\"id\",\"name\"],"
            "\"properties\":{"
            "\"id\":{\"type\":\"string\"},"
            "\"name\":{\"type\":\"string\"}"
            "}"
            "}");

        if ( !ctx.validate(schema) ) {
            g_log += "X";
            return;
        }

        g_log += "V";
    }
};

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
    response_type& response, const std::string& content_type = std::string(),
    const std::string& body = std::string())
{
    request_type request;
    request.set_method(method);
    request.set_target(target);

    if ( !content_type.empty() ) {
        request.set_field("Content-Type", content_type);
    }

    buffer_type& buffer = request.body_container();
    buffer.clear();

    if ( !body.empty() ) {
        auto view = buffer.prepare(body.size());
        std::memcpy(view.data(), body.data(), body.size());
        buffer.commit(body.size());
    }

    return MINDSTACK_WEB_RUN_ROUTE(request, response);
}

int main()
{
    const std::string static_dir = "/tmp/mindstack_web_smoke";
    ::mkdir(static_dir.c_str(), 0700);

    {
        std::ofstream stream((static_dir + "/hello.txt").c_str());
        stream << "hello static";
    }

    {
        std::ofstream stream((static_dir + "/404.html").c_str());
        stream << "<h1>not found</h1>";
    }

    json_type web = json_type::object();
    web["static_path_prefix"] = static_dir;
    web["not_found_page"] = static_dir + "/404.html";

    json_type web_config = json_type::object();
    web_config["web"] = web;

    MINDSTACK_WEB_APP().load_config_from_json(web_config);

    MINDSTACK_WEB_USE(global_middleware);

    MINDSTACK_WEB_REGISTER_CONTROLLER(test_controller, method_type::get, "/ping",
        ping);
    MINDSTACK_WEB_REGISTER_CONTROLLER(test_controller, method_type::get,
        "/users/me", me);
    MINDSTACK_WEB_REGISTER_CONTROLLER(test_controller, method_type::get,
        "/users/:id", user, route_middleware);
    MINDSTACK_WEB_REGISTER_CONTROLLER(test_controller, method_type::get, "/boom",
        boom);
    MINDSTACK_WEB_REGISTER_CONTROLLER(test_controller, method_type::get,
        "/validate/:id", validated);
    MINDSTACK_WEB_REGISTER_CONTROLLER(test_controller, method_type::post,
        "/validate/:id", validated);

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

    MINDSTACK_WEB_REGISTER_SCHEDULE(10, timer_first);
    MINDSTACK_WEB_REGISTER_SCHEDULE(50, timer_second);
    MINDSTACK_WEB_REGISTER_CRON("0 0 1 1 *", cron_noop);

    std::thread schedule_thread([]() {
        MINDSTACK_WEB_APP().schedule();
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    MINDSTACK_WEB_APP().stop_schedule();
    schedule_thread.join();

    if ( g_timer_seq.load() != 2 ) {
        return 29;
    }

    {
        const cron::cronexpr expr = cron::make_cron("0 */15 * * * *");
        std::time_t now = std::time(0);
        std::time_t next = cron::cron_next(expr, now);

        if ( next == cron::INVALID_TIME || next <= now ) {
            return 30;
        }

        struct tm value;

        if ( ::localtime_r(&next, &value) == 0 ) {
            return 31;
        }

        if ( (value.tm_min % 15) != 0 ) {
            return 32;
        }
    }

    {
        bool thrown = false;

        try {
            cron::make_cron("bad cron");
        } catch ( const std::runtime_error& ) {
            thrown = true;
        }

        if ( !thrown ) {
            return 33;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( run(method_type::get, "/hello.txt", response) ) {
            return 36;
        }

        if ( g_log != "gg" ) {
            return 37;
        }

        if ( response.get_status() != status_type::ok ) {
            return 38;
        }

        auto type_iter = response.get_field("Content-Type");

        if ( type_iter == response.field_end()
            || type_iter->second.find("text/plain") == std::string::npos ) {
            return 39;
        }

        const buffer_type& buffer = response.body_container();
        const std::string content(
            static_cast<const char*>(buffer.data()), buffer.size());

        if ( content != "hello static" ) {
            return 40;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( run(method_type::get, "/no-such-file", response) ) {
            return 41;
        }

        if ( g_log != "gg" ) {
            return 42;
        }

        if ( response.get_status() != status_type::not_found ) {
            return 43;
        }

        auto type_iter = response.get_field("Content-Type");

        if ( type_iter == response.field_end()
            || type_iter->second.find("text/html") == std::string::npos ) {
            return 44;
        }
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

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::get, "/validate/7?name=tom", response) ) {
            return 16;
        }

        if ( g_log != "gVg" ) {
            return 17;
        }

        if ( response.get_status() != status_type::ok ) {
            return 18;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::get, "/validate/7", response) ) {
            return 19;
        }

        if ( g_log != "gXg" ) {
            return 20;
        }

        if ( response.get_status() != status_type::bad_request ) {
            return 21;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::post, "/validate/7", response,
                "application/json", "{\"name\":\"bob\"}") ) {
            return 22;
        }

        if ( g_log != "gVg" ) {
            return 23;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::post, "/validate/7", response,
                "application/x-www-form-urlencoded", "name=bob") ) {
            return 24;
        }

        if ( g_log != "gVg" ) {
            return 25;
        }
    }

    {
        response_type response;
        g_log.clear();

        if ( !run(method_type::post, "/validate/7", response,
                "application/x-www-form-urlencoded", "other=1") ) {
            return 26;
        }

        if ( g_log != "gXg" ) {
            return 27;
        }

        if ( response.get_status() != status_type::bad_request ) {
            return 28;
        }
    }

    return 0;
}
