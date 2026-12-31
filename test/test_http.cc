#include <string>

#include "test.hpp"
#include "mindstack/core/http/http.hpp"

namespace
{

std::string response_header(const mindstack::http::response_type& response,
    const std::string& name)
{
    auto iter = response.get_field(name);

    if ( iter == response.field_end() ) {
        return std::string();
    }

    return iter->second;
}

std::string response_body(const mindstack::http::response_type& response)
{
    const lcy::bytra::flat_buffer& buffer = response.body_container();

    return std::string(static_cast<const char*>(buffer.data()), buffer.size());
}

}

TEST_CASE(http_method_version_status)
{
    TEST_ASSERT_EQ(mindstack::http::method_to_string(
        mindstack::http::method_type::get), std::string("GET"));
    TEST_ASSERT_EQ(mindstack::http::method_to_string(
        static_cast<mindstack::http::method_type>(999), "X"),
        std::string("X"));

    mindstack::http::method_type method = mindstack::http::method_type::get;
    TEST_ASSERT(mindstack::http::method_from_string("POST", method));
    TEST_ASSERT(method == mindstack::http::method_type::post);
    TEST_ASSERT(!mindstack::http::method_from_string("BAD", method));

    TEST_ASSERT_EQ(mindstack::http::version_to_string(
        mindstack::http::version_type::http_1_1),
        std::string("HTTP/1.1"));
    TEST_ASSERT_EQ(mindstack::http::version_to_string(
        static_cast<mindstack::http::version_type>(99), "none"),
        std::string("none"));

    mindstack::http::version_type version =
        mindstack::http::version_type::http_1_1;
    TEST_ASSERT(mindstack::http::version_from_string("HTTP/1.0", version));
    TEST_ASSERT(version == mindstack::http::version_type::http_1_0);
    TEST_ASSERT(!mindstack::http::version_from_string("HTTP/2", version));

    TEST_ASSERT_EQ(mindstack::http::status_to_string(
        mindstack::http::status_type::ok), std::string("200"));
    TEST_ASSERT_EQ(mindstack::http::status_to_reason(
        mindstack::http::status_type::not_found), std::string("Not Found"));
    TEST_ASSERT_EQ(mindstack::http::status_to_reason(
        static_cast<mindstack::http::status_type>(999), "Unknown"),
        std::string("Unknown"));

    mindstack::http::status_type status =
        mindstack::http::status_type::ok;
    TEST_ASSERT(mindstack::http::status_from_string("404", status));
    TEST_ASSERT(status == mindstack::http::status_type::not_found);
    TEST_ASSERT(!mindstack::http::status_from_string("999", status));
}

TEST_CASE(http_response_helpers)
{
    mindstack::http::response_type response;
    mindstack::http::set_response_body(response,
        "text/plain", "hello");
    TEST_ASSERT_EQ(response_header(response, "Content-Type"),
        std::string("text/plain"));
    TEST_ASSERT_EQ(response_header(response, "Content-Length"),
        std::string("5"));
    TEST_ASSERT_EQ(response_body(response), std::string("hello"));

    mindstack::http::set_response_body(response,
        "application/json", "{}");
    TEST_ASSERT_EQ(response_header(response, "Content-Type"),
        std::string("application/json"));
    TEST_ASSERT_EQ(response_header(response, "Content-Length"),
        std::string("2"));
    TEST_ASSERT_EQ(response_body(response), std::string("{}"));

    mindstack::http::set_response_body(response, "text/plain", "");
    TEST_ASSERT_EQ(response_header(response, "Content-Length"),
        std::string("0"));
    TEST_ASSERT_EQ(response_body(response), std::string(""));

    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/x",
        mindstack::http::version_type::http_1_0);
    mindstack::http::response_type error_response;
    mindstack::http::set_error_response(request, error_response, "boom");
    TEST_ASSERT(error_response.get_status()
        == mindstack::http::status_type::internal_server_error);
    TEST_ASSERT(error_response.get_version()
        == mindstack::http::version_type::http_1_0);
    TEST_ASSERT_EQ(response_body(error_response), std::string("boom"));
    TEST_ASSERT_EQ(response_header(error_response, "Content-Type"),
        std::string("text/plain; charset=utf-8"));
}

TEST_CASE(http_url_decode)
{
    TEST_ASSERT_EQ(mindstack::http::url_decode(""), std::string());
    TEST_ASSERT_EQ(mindstack::http::url_decode("hello+world"),
        std::string("hello world"));
    TEST_ASSERT_EQ(mindstack::http::url_decode("hello%20world"),
        std::string("hello world"));
    TEST_ASSERT_EQ(mindstack::http::url_decode("a+b%20c", false),
        std::string("a+b c"));
    TEST_ASSERT_EQ(mindstack::http::url_decode("a%2Fb"),
        std::string("a/b"));
}

TEST_CASE(http_parse_form_data)
{
    mindstack::json_type data;
    mindstack::http::parse_form_data("", data);
    TEST_ASSERT(data.is_object());
    TEST_ASSERT(data.empty());

    mindstack::http::parse_form_data(
        "a=1&b=hello%20world&c&d=x=y&&e=", data);
    TEST_ASSERT_EQ(data["a"].get<std::string>(), std::string("1"));
    TEST_ASSERT_EQ(data["b"].get<std::string>(), std::string("hello world"));
    TEST_ASSERT_EQ(data["c"].get<std::string>(), std::string());
    TEST_ASSERT_EQ(data["d"].get<std::string>(), std::string("x=y"));
    TEST_ASSERT_EQ(data["e"].get<std::string>(), std::string());
}

TEST_CASE(http_parse_url)
{
    std::string path;
    mindstack::json_type query;

    TEST_ASSERT(mindstack::http::parse_url(
        "/a/b?x=1&flag&y=two", path, query));
    TEST_ASSERT_EQ(path, std::string("/a/b"));
    TEST_ASSERT_EQ(query["x"].get<std::string>(), std::string("1"));
    TEST_ASSERT_EQ(query["flag"].get<std::string>(), std::string());
    TEST_ASSERT_EQ(query["y"].get<std::string>(), std::string("two"));

    TEST_ASSERT(mindstack::http::parse_url("/", path, query));
    TEST_ASSERT_EQ(path, std::string("/"));
    TEST_ASSERT(query.empty());

    TEST_ASSERT(mindstack::http::parse_url("/plain", path, query));
    TEST_ASSERT_EQ(path, std::string("/plain"));
    TEST_ASSERT(query.is_object());

    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/p/q?k=v",
        mindstack::http::version_type::http_1_1);
    TEST_ASSERT(mindstack::http::parse_url(request, path, query));
    TEST_ASSERT_EQ(path, std::string("/p/q"));
    TEST_ASSERT_EQ(query["k"].get<std::string>(), std::string("v"));
}

TEST_CASE(http_parse_cookies)
{
    mindstack::json_type cookies;
    mindstack::http::parse_cookies("", cookies);
    TEST_ASSERT(cookies.is_object());
    TEST_ASSERT(cookies.empty());

    mindstack::http::parse_cookies(
        " a=1; b=\"quoted\"; c; =bad; d = spaced ", cookies);
    TEST_ASSERT_EQ(cookies["a"].get<std::string>(), std::string("1"));
    TEST_ASSERT_EQ(cookies["b"].get<std::string>(), std::string("quoted"));
    TEST_ASSERT_EQ(cookies["c"].get<std::string>(), std::string());
    TEST_ASSERT_EQ(cookies["d"].get<std::string>(), std::string("spaced"));
    TEST_ASSERT(!cookies.contains(""));

    mindstack::http::request_type request;
    request.set_field("Cookie", "token=abc; theme=dark");
    mindstack::http::parse_cookies(request, cookies);
    TEST_ASSERT_EQ(cookies["token"].get<std::string>(), std::string("abc"));
    TEST_ASSERT_EQ(cookies["theme"].get<std::string>(), std::string("dark"));

    mindstack::http::request_type empty_request;
    mindstack::http::parse_cookies(empty_request, cookies);
    TEST_ASSERT(cookies.is_object());
    TEST_ASSERT(cookies.empty());
}
