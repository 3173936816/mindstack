#include <cstring>
#include <iostream>
#include <string>

#include "mindstack/core/json.hpp"
#include "mindstack/core/version.hpp"
#include "mindstack/core/web/web.hpp"

#include "mindstack/app/controller_interface.hpp"
#include "mindstack/app/helper_interface.hpp"
#include "mindstack/app/middleware_interface.hpp"
#include "mindstack/app/service_interface.hpp"

using namespace mindstack::core;
using namespace mindstack::core::web::detail;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++g_checks;                                                     \
        if ( !(cond) ) {                                                \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": " #cond << std::endl;                       \
        }                                                               \
    } while ( 0 )

static void run_test(const char* name, void (*test)())
{
    const int checks_before = g_checks;
    const int failures_before = g_failures;

    std::cout << "[ RUN  ] " << name << std::endl << std::flush;
    test();

    const int checks = g_checks - checks_before;
    const int failures = g_failures - failures_before;

    if ( failures == 0 ) {
        std::cout << "[  OK  ] " << name << " (" << checks << " checks)"
                  << std::endl;
    } else {
        std::cout << "[ FAIL ] " << name << " ("
                  << failures << " of " << checks << " checks failed)"
                  << std::endl;
    }
}

static bool run(method_type method, const std::string& target,
    response_type& response)
{
    request_type request;
    request.set_method(method);
    request.set_target(target);

    return MINDSTACK_WEB_RUN_ROUTE(request, response);
}

static std::string body_of(response_type& response)
{
    const buffer_type& buffer = response.body_container();

    if ( buffer.size() == 0 ) {
        return std::string();
    }

    return std::string(
        static_cast<const char*>(buffer.data()), buffer.size());
}

static bool has_field(const response_type& response,
    const std::string& name, const std::string& expected)
{
    auto iter = response.get_field(name);

    return iter != response.field_end() && iter->second == expected;
}

static void test_home()
{
    response_type response;

    CHECK(run(method_type::get, "/", response));
    CHECK(response.get_status() == status_type::ok);
    CHECK(body_of(response).find("<title>MindStack</title>")
        != std::string::npos);

    response_type health;
    CHECK(run(method_type::get, "/healthz", health));
    CHECK(health.get_status() == status_type::ok);
    CHECK(body_of(health) == "health check passed");
}

static void test_middleware_headers()
{
    response_type response;

    CHECK(run(method_type::get, "/healthz", response));

    CHECK(has_field(response, "X-Server", "mindstack"));
    CHECK(has_field(response, "X-Server-Version",
        mindstack::core::version()));
    CHECK(has_field(response, "X-Powered-By", "mindstack"));
}

static void test_dashboard_auth()
{
    response_type missing;

    CHECK(run(method_type::get, "/dashboard", missing));
    CHECK(missing.get_status() == status_type::unauthorized);
    CHECK(body_of(missing).find("unauthorized") != std::string::npos);

    response_type wrong;

    CHECK(run(method_type::get, "/dashboard?token=wrong", wrong));
    CHECK(wrong.get_status() == status_type::unauthorized);
}

static void test_dashboard()
{
    response_type response;

    CHECK(run(method_type::get, "/dashboard?token=mindstack", response));
    CHECK(response.get_status() == status_type::ok);

    const std::string body = body_of(response);
    CHECK(body.find("id=\"requests\"") != std::string::npos);
    CHECK(body.find("id=\"uptime\"") != std::string::npos);
    CHECK(body.find("id=\"memory\"") != std::string::npos);
    CHECK(body.find("id=\"threads\"") != std::string::npos);

    response_type refresh;

    CHECK(run(method_type::get,
        "/dashboard?token=mindstack&refresh=2", refresh));
    CHECK(refresh.get_status() == status_type::ok);
    CHECK(body_of(refresh).find("Number('2')") != std::string::npos);

    response_type invalid;

    CHECK(run(method_type::get,
        "/dashboard?token=mindstack&refresh=abc", invalid));
    CHECK(invalid.get_status() == status_type::bad_request);
    CHECK(body_of(invalid).find("invalid request") != std::string::npos);
}

static void test_greet()
{
    response_type response;

    CHECK(run(method_type::get, "/greet/Alice", response));
    CHECK(response.get_status() == status_type::ok);
    CHECK(body_of(response) == "Hello, Alice!");
}

int main()
{
    mindstack::app::load_app_service();
    mindstack::app::load_app_controller();
    mindstack::app::load_app_helper();
    mindstack::app::load_app_middleware();

    run_test("home", test_home);
    run_test("middleware_headers", test_middleware_headers);
    run_test("dashboard_auth", test_dashboard_auth);
    run_test("dashboard", test_dashboard);
    run_test("greet", test_greet);

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
