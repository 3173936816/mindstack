#include <string>
#include <memory>
#include <cstring>

#include <curl/curl.h>

#include "test.hpp"
#include "mindstack/core/init/init.hpp"
#include "mindstack/core/init/curl/global_init.hpp"
#include "mindstack/core/init/web/middleware/access.hpp"
#include "mindstack/core/init/web/middleware/cors.hpp"
#include "mindstack/core/init/web/middleware/server_message.hpp"
#include "mindstack/core/init/web/middleware/detail/cors.hpp"

namespace
{

mindstack::json_type cors_web_config(const std::string& cors_json)
{
    mindstack::json_type cors = mindstack::test::json_parse(cors_json);
    return mindstack::json_type{
        {"web", {
            {"static_path", ""},
            {"not_found_page", ""},
            {"cors", cors}
        }}
    };
}

std::string get_header(const mindstack::http::response_type& response,
    const std::string& name)
{
    auto iter = response.get_field(name);

    if ( iter == response.field_end() ) {
        return std::string();
    }

    return iter->second;
}

std::string get_request_target(
    const mindstack::http::request_type& request)
{
    return request.get_target();
}

void configure_disabled_log()
{
    mindstack::json_type log_cfg = {
        {"enable", false},
        {"sinks", mindstack::json_type::array()},
        {"loggers", mindstack::json_type::array()}
    };
    mindstack::log::detail::manager::instance().load_from_json(
        mindstack::json_type{{"log", log_cfg}});
}

}

TEST_CASE(init_cors_detail)
{
    using mindstack::init::detail::cors_string_has_wildcard;
    using mindstack::init::detail::cors_string_allows;
    using mindstack::init::detail::cors_list_has_wildcard;
    using mindstack::init::detail::cors_list_allows;
    using mindstack::init::detail::cors_headers_allowed;
    using mindstack::init::detail::cors_join_list;
    using mindstack::init::detail::cors_get_header;

    TEST_ASSERT(cors_string_has_wildcard("*"));
    TEST_ASSERT(cors_string_has_wildcard("a, *"));
    TEST_ASSERT(cors_string_has_wildcard(" a , b , * "));
    TEST_ASSERT(!cors_string_has_wildcard("a,b"));
    TEST_ASSERT(!cors_string_has_wildcard(""));

    TEST_ASSERT(cors_string_allows("*", "anything", false));
    TEST_ASSERT(cors_string_allows("a, b", "b", false));
    TEST_ASSERT(!cors_string_allows("a, b", "c", false));
    TEST_ASSERT(cors_string_allows("x-test, Content-Type",
        "content-type", true));
    TEST_ASSERT(!cors_string_allows("x-test, Content-Type",
        "content-type", false));

    mindstack::json_type cors = mindstack::test::json_parse(
        "{\"allow_origins\":[\"http://a.com\",\"*\"],"
        "\"allow_methods\":\"GET, POST\","
        "\"allow_headers\":[\"X-Test\",\"Content-Type\"],"
        "\"expose_headers\":[\"X-A\",\"X-B\"]}");

    TEST_ASSERT(cors_list_has_wildcard(cors, "allow_origins"));
    TEST_ASSERT(!cors_list_has_wildcard(cors, "allow_methods"));
    TEST_ASSERT(cors_list_has_wildcard(cors, "missing_key"));
    TEST_ASSERT(cors_list_allows(cors, "allow_origins",
        "http://a.com", false));
    TEST_ASSERT(cors_list_allows(cors, "allow_methods", "post", true));
    TEST_ASSERT(!cors_list_allows(cors, "allow_methods", "DELETE", true));
    TEST_ASSERT(cors_list_allows(cors, "missing_key", "x", false));

    mindstack::json_type string_cors = mindstack::test::json_parse(
        "{\"allow_origins\":\"*\",\"allow_headers\":\"X-A, X-B\"}");
    TEST_ASSERT(cors_list_has_wildcard(string_cors, "allow_origins"));
    TEST_ASSERT(!cors_list_has_wildcard(string_cors, "allow_headers"));
    TEST_ASSERT(cors_list_allows(string_cors, "allow_headers", "x-a", true));

    mindstack::json_type number_cors = mindstack::test::json_parse(
        "{\"allow_origins\":1}");
    TEST_ASSERT(!cors_list_has_wildcard(number_cors, "allow_origins"));
    TEST_ASSERT(cors_list_allows(number_cors, "allow_origins", "x", false));

    TEST_ASSERT(cors_headers_allowed(cors, "X-Test, Content-Type"));
    TEST_ASSERT(cors_headers_allowed(cors, "x-test,content-type"));
    TEST_ASSERT(!cors_headers_allowed(cors, "X-Test, X-Other"));
    TEST_ASSERT(cors_headers_allowed(cors, ""));
    TEST_ASSERT(cors_headers_allowed(cors, " , "));

    TEST_ASSERT_EQ(cors_join_list(cors, "expose_headers"),
        std::string("X-A, X-B"));
    TEST_ASSERT_EQ(cors_join_list(string_cors, "allow_origins"),
        std::string("*"));
    TEST_ASSERT_EQ(cors_join_list(cors, "missing_key"),
        std::string());
    TEST_ASSERT_EQ(cors_join_list(number_cors, "allow_origins"),
        std::string());

    mindstack::http::request_type request;
    request.set_field("Origin", "http://a.com");
    mindstack::http::response_type response;
    mindstack::web::detail::context ctx(request, response);
    TEST_ASSERT_EQ(cors_get_header(ctx, "Origin"),
        std::string("http://a.com"));
    TEST_ASSERT_EQ(cors_get_header(ctx, "Missing"), std::string());
}

TEST_CASE(init_cors_middleware)
{
    mindstack::web::detail::manager& manager =
        mindstack::web::detail::manager::instance();
    mindstack::init::cors middleware;

    manager.load_from_json(cors_web_config(
        "{\"enable\":true,"
        "\"allow_origins\":[\"http://a.com\"],"
        "\"allow_methods\":[\"GET\",\"POST\"],"
        "\"allow_headers\":[\"X-Test\",\"Content-Type\"],"
        "\"expose_headers\":[\"X-Out\"],"
        "\"allow_credentials\":false,"
        "\"max_age\":123}"));

    {
        mindstack::http::request_type request(
            mindstack::http::method_type::get, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://a.com");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(next_called);
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Allow-Origin"),
            std::string("http://a.com"));
        TEST_ASSERT_EQ(get_header(response, "Vary"), std::string("Origin"));
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Expose-Headers"),
            std::string("X-Out"));
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Credentials"), std::string());
    }

    {
        mindstack::http::request_type request;
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(next_called);
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Origin"), std::string());
    }

    {
        mindstack::http::request_type request;
        request.set_field("Origin", "http://b.com");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(next_called);
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Origin"), std::string());
    }

    {
        mindstack::http::request_type request(
            mindstack::http::method_type::options, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://a.com");
        request.set_field("Access-Control-Request-Method", "POST");
        request.set_field("Access-Control-Request-Headers", "X-Test");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(!next_called);
        TEST_ASSERT(response.get_status()
            == mindstack::http::status_type::no_content);
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Methods"), std::string("POST"));
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Headers"), std::string("X-Test"));
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Max-Age"),
            std::string("123"));
        TEST_ASSERT_EQ(get_header(response, "Vary"),
            std::string("Origin, Access-Control-Request-Method, "
                "Access-Control-Request-Headers"));
    }

    {
        mindstack::http::request_type request(
            mindstack::http::method_type::options, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://a.com");
        request.set_field("Access-Control-Request-Method", "DELETE");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(!next_called);
        TEST_ASSERT(response.get_status()
            == mindstack::http::status_type::forbidden);
    }

    {
        mindstack::http::request_type request(
            mindstack::http::method_type::options, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://a.com");
        request.set_field("Access-Control-Request-Method", "GET");
        request.set_field("Access-Control-Request-Headers", "X-Bad");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(!next_called);
        TEST_ASSERT(response.get_status()
            == mindstack::http::status_type::forbidden);
    }

    {
        mindstack::http::request_type request(
            mindstack::http::method_type::options, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://evil.com");
        request.set_field("Access-Control-Request-Method", "GET");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(!next_called);
        TEST_ASSERT(response.get_status()
            == mindstack::http::status_type::forbidden);
    }

    {
        mindstack::http::request_type request(
            mindstack::http::method_type::options, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://a.com");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(next_called);
        TEST_ASSERT(response.get_status()
            == mindstack::http::status_type::ok);
    }

    manager.load_from_json(cors_web_config(
        "{\"enable\":true,\"allow_origins\":[\"*\"],"
        "\"allow_methods\":[\"*\"],\"allow_headers\":[\"*\"],"
        "\"expose_headers\":[\"*\"],\"allow_credentials\":false}"));
    {
        mindstack::http::request_type request;
        request.set_field("Origin", "http://any.com");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        middleware.handle(ctx, []() {});
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Allow-Origin"),
            std::string("*"));
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Expose-Headers"),
            std::string());
    }
    {
        mindstack::http::request_type request(
            mindstack::http::method_type::options, "/",
            mindstack::http::version_type::http_1_1);
        request.set_field("Origin", "http://any.com");
        request.set_field("Access-Control-Request-Method", "GET");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(!next_called);
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Max-Age"),
            std::string("600"));
    }

    manager.load_from_json(cors_web_config(
        "{\"enable\":true,\"allow_origins\":[\"*\"],"
        "\"allow_credentials\":true}"));
    {
        mindstack::http::request_type request;
        request.set_field("Origin", "http://any.com");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        middleware.handle(ctx, []() {});
        TEST_ASSERT_EQ(get_header(response, "Access-Control-Allow-Origin"),
            std::string("http://any.com"));
        TEST_ASSERT_EQ(get_header(response, "Vary"), std::string("Origin"));
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Credentials"), std::string("true"));
    }

    manager.load_from_json(cors_web_config("{\"enable\":false}"));
    {
        mindstack::http::request_type request;
        request.set_field("Origin", "http://a.com");
        mindstack::http::response_type response;
        mindstack::web::detail::context ctx(request, response);
        bool next_called = false;
        middleware.handle(ctx, [&next_called]() {
            next_called = true;
        });
        TEST_ASSERT(next_called);
        TEST_ASSERT_EQ(get_header(response,
            "Access-Control-Allow-Origin"), std::string());
    }

    manager.load_from_json(cors_web_config("{}"));
}

TEST_CASE(init_server_message_middleware)
{
    mindstack::init::server_message middleware;
    mindstack::http::request_type request;
    mindstack::http::response_type response;
    mindstack::web::detail::context ctx(request, response);
    bool next_called = false;
    middleware.handle(ctx, [&next_called]() {
        next_called = true;
    });
    TEST_ASSERT(next_called);
    TEST_ASSERT_EQ(get_header(response, "X-Server"), std::string("mindstack"));
    TEST_ASSERT_EQ(get_header(response, "X-Powered-By"),
        std::string("mindstack"));
    TEST_ASSERT_EQ(get_header(response, "Server"),
        std::string("mindstack/") + mindstack::version());
    TEST_ASSERT_EQ(get_header(response, "X-Server-Version"),
        std::string(mindstack::version()));
}

TEST_CASE(init_access_middleware)
{
    configure_disabled_log();

    mindstack::init::access middleware;
    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/access",
        mindstack::http::version_type::http_1_1);
    request.set_field("X-Peer-Addr", "127.0.0.1:1234");
    mindstack::http::response_type response;
    mindstack::web::detail::context ctx(request, response);
    bool next_called = false;
    middleware.handle(ctx, [&next_called, &ctx]() {
        next_called = true;
        ctx.set_body("ok");
    });
    TEST_ASSERT(next_called);
    TEST_ASSERT_EQ(get_header(response, "Content-Length"),
        std::string("2"));

    mindstack::http::request_type plain_request;
    mindstack::http::response_type plain_response;
    mindstack::web::detail::context plain_ctx(plain_request, plain_response);
    next_called = false;
    middleware.handle(plain_ctx, [&next_called]() {
        next_called = true;
    });
    TEST_ASSERT(next_called);
}

TEST_CASE(init_curl_global)
{
    mindstack::init::curl::global_init();
    void* version = static_cast<void*>(
        const_cast<char*>(curl_version()));
    TEST_ASSERT(version != 0);
    mindstack::init::curl::global_uninit();

    mindstack::init::init();
    mindstack::init::uninit();
    (void)get_request_target;
}
