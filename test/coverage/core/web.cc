#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/web.hpp"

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

template <typename Expected, typename Actual>
static void check_eq(const char* file, int line,
    const char* expected_expr, const char* actual_expr,
    const Expected& expected, const Actual& actual)
{
    ++g_checks;
    if ( !(expected == actual) ) {
        ++g_failures;
        std::cerr << "FAILED " << file << ":" << line << ": "
                  << expected_expr << " == " << actual_expr << std::endl
                  << "  expected: " << expected << std::endl
                  << "  actual  : " << actual << std::endl;
    }
}

#define CHECK_EQ(expected, actual) \
    check_eq(__FILE__, __LINE__, #expected, #actual, (expected), (actual))

#define CHECK_THROW(expr, extype)                                       \
    do {                                                                \
        ++g_checks;                                                     \
        bool caught_ = false;                                           \
        try {                                                           \
            expr;                                                       \
        } catch ( const extype& ) {                                     \
            caught_ = true;                                             \
        } catch ( ... ) {                                               \
        }                                                               \
        if ( !caught_ ) {                                               \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": expected " #extype " from " #expr          \
                      << std::endl;                                     \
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

static std::string test_dir()
{
    return "/tmp/mindstack_web_coverage_"
        + std::to_string(::getpid());
}

static std::string test_path(const std::string& name)
{
    return test_dir() + "/" + name;
}

static void write_file(const std::string& path, const std::string& content)
{
    std::ofstream out(path.c_str(), std::ios::binary);
    out << content;
}

static void set_body(request_type& request, const std::string& content_type,
    const std::string& body)
{
    request.set_field("Content-Type", content_type);

    buffer_type& buffer = request.body_container();
    buffer.clear();

    if ( !body.empty() ) {
        auto view = buffer.prepare(body.size());
        std::memcpy(view.data(), body.data(), body.size());
        buffer.commit(body.size());
    }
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

static void test_url()
{
    CHECK_EQ(std::string("hello"), url_decode("hello"));
    CHECK_EQ(std::string("a b"), url_decode("a+b"));
    CHECK_EQ(std::string("a+b"), url_decode("a+b", false));
    CHECK_EQ(std::string(" A%zz%"), url_decode("%20%41%zz%"));
    CHECK_EQ(std::string("A"), url_decode("%41"));
    CHECK_EQ(std::string("AB"), url_decode("%41%42", false));

    CHECK_EQ(std::string("abc1"), lowercase("AbC1"));
    CHECK_EQ(std::string(""), lowercase(""));

    CHECK(starts_with("abcdef", "abc"));
    CHECK(starts_with("abc", ""));
    CHECK(!starts_with("ab", "abc"));

    CHECK_EQ(std::string("/a/b"), parse_path("/a/b?x=1#frag"));
    CHECK_EQ(std::string("/a"), parse_path("/a"));
    CHECK_EQ(std::string(""), parse_path("?x=1"));

    const json_type query = parse_query(
        "/users?name=tom&id=7&empty=&plus=a+b&name=second");
    CHECK_EQ(std::string("second"), query["name"].get<std::string>());
    CHECK_EQ(std::string("7"), query["id"].get<std::string>());
    CHECK_EQ(std::string(""), query["empty"].get<std::string>());
    CHECK_EQ(std::string("a b"), query["plus"].get<std::string>());
    CHECK(parse_query("/users").empty());

    json_type form;
    parse_form_encoded("a=1&b=two&c", form);
    CHECK_EQ(std::string("1"), form["a"].get<std::string>());
    CHECK_EQ(std::string("two"), form["b"].get<std::string>());
    CHECK_EQ(std::string(""), form["c"].get<std::string>());
}

static void test_route_pattern()
{
    CHECK(is_dynamic_pattern("/users/:id"));
    CHECK(is_dynamic_pattern("/files/*"));
    CHECK(!is_dynamic_pattern("/users"));

    CHECK_EQ(std::string("/"), normalize_path(""));
    CHECK_EQ(std::string("/"), normalize_path("/"));
    CHECK_EQ(std::string("/a"), normalize_path("/a/"));
    CHECK_EQ(std::string("/a"), normalize_path("/a///"));
    CHECK_EQ(std::string("/a/b"), normalize_path("/a/b"));

    const std::list<std::string> parts = split_path("/a/b/c");
    CHECK_EQ(static_cast<std::size_t>(3), parts.size());
    CHECK(split_path("/").empty());
    CHECK(split_path("///").empty());

    json_type params = json_type::object();
    CHECK(match_pattern("/users/:id", "/users/42", params));
    CHECK_EQ(std::string("42"), params["id"].get<std::string>());

    params = json_type::object();
    CHECK(match_pattern("/files/*", "/files/a/b.txt", params));
    CHECK_EQ(std::string("a/b.txt"), params["path"].get<std::string>());

    params = json_type::object();
    CHECK(match_pattern("/users/:id", "/users/john%20doe", params));
    CHECK_EQ(std::string("john doe"), params["id"].get<std::string>());

    params = json_type::object();
    CHECK(!match_pattern("/users/:id", "/users", params));
    CHECK(!match_pattern("/users/:id", "/users/", params));
    CHECK(!match_pattern("/a/b", "/a/c", params));
    CHECK(!match_pattern("/a", "/a/b", params));
}

static void test_file()
{
    ::mkdir(test_dir().c_str(), 0700);

    write_file(test_path("hello.txt"), "hello");

    std::string content;
    CHECK(read_file(test_path("hello.txt"), content));
    CHECK_EQ(std::string("hello"), content);

    std::string unchanged = "old";
    CHECK(!read_file(test_path("missing.txt"), unchanged));
    CHECK_EQ(std::string("old"), unchanged);

    CHECK(is_safe_relative_path("a/b"));
    CHECK(is_safe_relative_path("a/b.txt"));
    CHECK(is_safe_relative_path("a/..b"));
    CHECK(!is_safe_relative_path(""));
    CHECK(!is_safe_relative_path("/abs"));
    CHECK(!is_safe_relative_path("a/../b"));
    CHECK(!is_safe_relative_path(".."));
    CHECK(!is_safe_relative_path("../x"));

    CHECK_EQ(std::string("text/html; charset=utf-8"), mime_type("a.html"));
    CHECK_EQ(std::string("text/html; charset=utf-8"), mime_type("a.htm"));
    CHECK_EQ(std::string("text/css; charset=utf-8"), mime_type("a.css"));
    CHECK_EQ(std::string("application/javascript; charset=utf-8"),
        mime_type("a.js"));
    CHECK_EQ(std::string("application/json; charset=utf-8"),
        mime_type("a.json"));
    CHECK_EQ(std::string("text/plain; charset=utf-8"), mime_type("a.txt"));
    CHECK_EQ(std::string("image/svg+xml"), mime_type("a.svg"));
    CHECK_EQ(std::string("image/png"), mime_type("a.png"));
    CHECK_EQ(std::string("image/jpeg"), mime_type("a.jpg"));
    CHECK_EQ(std::string("image/jpeg"), mime_type("a.jpeg"));
    CHECK_EQ(std::string("image/gif"), mime_type("a.gif"));
    CHECK_EQ(std::string("image/x-icon"), mime_type("a.ico"));
    CHECK_EQ(std::string("font/woff"), mime_type("a.woff"));
    CHECK_EQ(std::string("font/woff2"), mime_type("a.woff2"));
    CHECK_EQ(std::string("application/octet-stream"), mime_type("a.bin"));
    CHECK_EQ(std::string("application/octet-stream"), mime_type("noext"));
    CHECK_EQ(std::string("text/html; charset=utf-8"), mime_type("A.HTML"));

    std::remove(test_path("hello.txt").c_str());
}

static void test_template_render()
{
    const std::string path = test_path("view.html");

    write_file(path,
        "Hello {{name}}!"
        "{{#show}} SHOW{{/show}}"
        "{{#hide}} HIDE{{/hide}}"
        "{{#items}} [{{name}}]{{/items}}"
        "{{^empty}} EMPTY{{/empty}}"
        " count={{count}}");

    const json_type data = R"({
        "name": "World",
        "show": true,
        "hide": false,
        "items": [{"name": "a"}, {"name": "b"}],
        "empty": [],
        "count": 42
    })"_json;

    CHECK_EQ(std::string("Hello World! SHOW [a] [b] EMPTY count=42"),
        render_template(path, data));

    const std::string escape_path = test_path("escape.html");
    write_file(escape_path, "{{name}}|{{{name}}}");

    CHECK_EQ(std::string("&lt;b&gt;|<b>"),
        render_template(escape_path,
            json_type{{"name", "<b>"}}));

    const std::string value_path = test_path("values.html");
    write_file(value_path, "{{i}}|{{u}}|{{d}}|{{n}}|{{s}}");

    json_type values = json_type::object();
    values["i"] = 42;
    values["u"] = 7u;
    values["d"] = 1.25;
    values["n"] = nullptr;
    values["s"] = "x";

    CHECK_EQ(std::string("42|7|1.25||x"),
        render_template(value_path, values));

    CHECK_THROW(render_template(test_path("missing.html"), json_type::object()),
        std::runtime_error);

    std::remove(path.c_str());
    std::remove(escape_path.c_str());
    std::remove(value_path.c_str());
}

static void test_context_request()
{
    request_type request;
    request.set_method(method_type::get);
    request.set_target("/users/42?name=tom&id=7");

    response_type response;
    context ctx(request, response);

    CHECK_EQ(std::string("/users/42"), ctx.get_path());
    CHECK_EQ(std::string("tom"),
        ctx.get_query().at("name").get<std::string>());
    CHECK_EQ(std::string("7"),
        ctx.get_query().at("id").get<std::string>());
    CHECK(ctx.get_params().is_object());
    CHECK(ctx.get_params().empty());
    CHECK(&ctx.get_request() == &request);
    CHECK(&ctx.get_response() == &response);
}

static void test_context_body()
{
    {
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/x");
        set_body(request, "application/json", R"({"name":"tom","id":1})");

        response_type response;
        context ctx(request, response);

        CHECK(ctx.get_body().is_object());
        CHECK_EQ(std::string("tom"),
            ctx.get_body().at("name").get<std::string>());
        CHECK_EQ(1, ctx.get_body().at("id").get<int>());
    }

    {
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/x");
        set_body(request, "application/x-www-form-urlencoded",
            "name=tom&id=7");

        response_type response;
        context ctx(request, response);

        CHECK_EQ(std::string("tom"),
            ctx.get_body().at("name").get<std::string>());
        CHECK_EQ(std::string("7"),
            ctx.get_body().at("id").get<std::string>());
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x");

        response_type response;
        context ctx(request, response);

        CHECK(ctx.get_body().is_object());
        CHECK(ctx.get_body().empty());
    }

    {
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/x");
        set_body(request, "application/json", "{not json");

        response_type response;
        context ctx(request, response);

        CHECK(ctx.get_body().is_object());
        CHECK(ctx.get_body().empty());
    }

    {
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/x");
        set_body(request, "application/json", "[1,2]");

        response_type response;
        context ctx(request, response);

        CHECK(ctx.get_body().is_object());
        CHECK(ctx.get_body().empty());
    }
}

static void test_context_response()
{
    request_type request;
    request.set_method(method_type::get);
    request.set_target("/x");

    response_type response;
    context ctx(request, response);

    ctx.set_status(status_type::created);
    CHECK_EQ(status_type::created, response.get_status());

    ctx.set_content_type("text/plain");
    CHECK(has_field(response, "Content-Type", "text/plain"));

    ctx.set_body("hello");
    CHECK_EQ(std::string("hello"), body_of(response));
    CHECK(has_field(response, "Content-Length", "5"));

    ctx.set_body("");
    CHECK_EQ(std::string(""), body_of(response));
    CHECK(has_field(response, "Content-Length", "0"));

    ctx.set_json_body(json_type{{"ok", true}});
    CHECK(has_field(response, "Content-Type",
        "application/json; charset=utf-8"));
    CHECK_EQ(true, json_type::parse(body_of(response)).at("ok").get<bool>());
}

static void test_context_validate()
{
    const json_type schema = R"({
        "type": "object",
        "required": ["id", "name"],
        "properties": {
            "id": {"type": "string"},
            "name": {"type": "string"}
        }
    })"_json;

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x?id=7&name=tom");

        response_type response;
        context ctx(request, response);

        CHECK(ctx.validate(schema));
        CHECK_EQ(status_type::ok, response.get_status());
    }

    {
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/x");
        set_body(request, "application/x-www-form-urlencoded",
            "id=7&name=tom");

        response_type response;
        context ctx(request, response);

        CHECK(ctx.validate(schema));
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x?id=7");

        response_type response;
        context ctx(request, response);

        CHECK(!ctx.validate(schema));
        CHECK_EQ(status_type::bad_request, response.get_status());
        CHECK(has_field(response, "Content-Type",
            "application/json; charset=utf-8"));
        CHECK(body_of(response).find("invalid request") != std::string::npos);
    }

    {
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/x");
        set_body(request, "application/json", R"({"id":7,"name":"tom"})");

        response_type response;
        context ctx(request, response);

        CHECK(!ctx.validate(schema));
        CHECK_EQ(status_type::bad_request, response.get_status());
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x");

        response_type response;
        context ctx(request, response);

        CHECK(!ctx.validate(json_type{{"required", 5}}));
        CHECK_EQ(status_type::internal_server_error, response.get_status());
        CHECK(body_of(response).find("invalid schema") != std::string::npos);
    }
}

static void test_context_render()
{
    {
        const std::string path = test_path("page.html");
        write_file(path, "Hello {{name}}!");

        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x");

        response_type response;
        context ctx(request, response);

        ctx.render_file(path, json_type{{"name", "World"}});

        CHECK_EQ(std::string("Hello World!"), body_of(response));
        CHECK(has_field(response, "Content-Type",
            "text/html; charset=utf-8"));

        std::remove(path.c_str());
    }

    {
        const std::string path = test_path("plain.html");
        write_file(path, "plain text");

        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x");

        response_type response;
        context ctx(request, response);

        ctx.render_file(path);
        CHECK_EQ(std::string("plain text"), body_of(response));

        std::remove(path.c_str());
    }

    {
        ::mkdir("app", 0700);
        ::mkdir("app/view", 0700);

        const std::string view = std::string("app/view/coverage_")
            + std::to_string(::getpid()) + ".html";
        write_file(view, "Value={{value}}");

        request_type request;
        request.set_method(method_type::get);
        request.set_target("/x");

        response_type response;
        context ctx(request, response);

        ctx.render(std::string("coverage_")
            + std::to_string(::getpid()) + ".html",
            json_type{{"value", 7}});

        CHECK_EQ(std::string("Value=7"), body_of(response));

        std::remove(view.c_str());
    }
}

static int g_ping_hits = 0;
static int g_dup_first_hits = 0;
static int g_dup_second_hits = 0;
static std::string g_middleware_order;

static void handler_ping(context& ctx)
{
    ++g_ping_hits;
    ctx.set_body("pong");
}

static void handler_user(context& ctx)
{
    ctx.set_body(ctx.get_params().value("id", ""));
}

static void handler_wild(context& ctx)
{
    ctx.set_body(ctx.get_params().value("path", ""));
}

static void handler_order(context&)
{
    g_middleware_order += "H";
}

static void handler_dup_first(context&)
{
    ++g_dup_first_hits;
}

static void handler_dup_second(context& ctx)
{
    ++g_dup_second_hits;
    ctx.set_body("second");
}

class order_a_middleware :
    public middleware_base
{
public:
    void handle(context&, next_func_type next) override
    {
        g_middleware_order += "a";
        next();
        g_middleware_order += "A";
    }
};

class order_b_middleware :
    public middleware_base
{
public:
    void handle(context&, next_func_type next) override
    {
        g_middleware_order += "b";
        next();
        g_middleware_order += "B";
    }
};

static bool route(router& r, method_type method, const std::string& target,
    response_type& response)
{
    request_type request;
    request.set_method(method);
    request.set_target(target);

    context ctx(request, response);
    return r.route(ctx);
}

static void test_router()
{
    router r;

    r.add_route(method_type::get, "/ping", handler_ping);
    r.add_route(method_type::get, "/users/:id", handler_user);
    r.add_route(method_type::get, "/files/*", handler_wild);
    r.add_route<order_a_middleware, order_b_middleware>(
        method_type::get, "/order", handler_order);

    {
        response_type response;
        CHECK(route(r, method_type::get, "/ping", response));
        CHECK_EQ(1, g_ping_hits);
        CHECK_EQ(std::string("pong"), body_of(response));
    }

    {
        response_type response;
        CHECK(route(r, method_type::get, "/ping/", response));
        CHECK_EQ(2, g_ping_hits);
    }

    {
        response_type response;
        CHECK(!route(r, method_type::post, "/ping", response));
        CHECK(!route(r, method_type::get, "/missing", response));
    }

    {
        response_type response;
        CHECK(route(r, method_type::get, "/users/42", response));
        CHECK_EQ(std::string("42"), body_of(response));
    }

    {
        response_type response;
        CHECK(route(r, method_type::get, "/files/a/b.txt", response));
        CHECK_EQ(std::string("a/b.txt"), body_of(response));
    }

    {
        g_middleware_order.clear();

        response_type response;
        CHECK(route(r, method_type::get, "/order", response));
        CHECK_EQ(std::string("abHBA"), g_middleware_order);
    }

    r.add_route(method_type::get, "/dup/:id", handler_dup_first);
    r.add_route(method_type::get, "/dup/:id", handler_dup_second);

    {
        response_type response;
        CHECK(route(r, method_type::get, "/dup/1", response));
        CHECK_EQ(0, g_dup_first_hits);
        CHECK_EQ(1, g_dup_second_hits);
        CHECK_EQ(std::string("second"), body_of(response));
    }
}

class coverage_service :
    public service_base<coverage_service>
{
public:
    int value = 1;
};

class missing_service :
    public service_base<missing_service>
{
};

class coverage_helper :
    public helper_base<coverage_helper>
{
public:
    int value = 2;
};

class missing_helper :
    public helper_base<missing_helper>
{
};

static void handler_ok(context& ctx)
{
    ctx.set_body("ok");
}

static void handler_boom(context&)
{
    throw std::runtime_error("boom");
}

static int g_app_middleware_hits = 0;

class app_test_middleware :
    public middleware_base
{
public:
    void handle(context& ctx, next_func_type next) override
    {
        ++g_app_middleware_hits;
        ctx.get_response().set_field("X-Coverage", "yes");
        next();
    }
};

static void test_application_config()
{
    CHECK_THROW(fetch_app().load_config_from_json(json_type::array({1})),
        std::runtime_error);
    CHECK_THROW(fetch_app().load_config_from_json(
        R"({"web": 1})"_json), std::runtime_error);
    CHECK_THROW(fetch_app().load_config_from_json(json_type::object()),
        std::runtime_error);
}

static void test_application_static()
{
    const std::string dir = test_dir();
    ::mkdir(dir.c_str(), 0700);

    write_file(dir + "/hello.txt", "hello static");
    write_file(dir + "/index.html", "<h1>index</h1>");
    write_file(dir + "/404.html", "<h1>not found</h1>");

    json_type web = json_type::object();
    web["static_path_prefix"] = dir;
    web["not_found_page"] = dir + "/404.html";

    fetch_app().load_config_from_json(json_type{{"web", web}});

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/hello.txt");

        response_type response;
        CHECK(!fetch_app().run_route(request, response));
        CHECK_EQ(status_type::ok, response.get_status());
        CHECK_EQ(std::string("hello static"), body_of(response));
        CHECK(has_field(response, "Content-Type", "text/plain; charset=utf-8"));
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/");

        response_type response;
        CHECK(!fetch_app().run_route(request, response));
        CHECK_EQ(status_type::ok, response.get_status());
        CHECK(body_of(response).find("<h1>index</h1>") != std::string::npos);
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/missing");

        response_type response;
        CHECK(!fetch_app().run_route(request, response));
        CHECK_EQ(status_type::not_found, response.get_status());
        CHECK(body_of(response).find("<h1>not found</h1>") != std::string::npos);
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/../secret.txt");

        response_type response;
        CHECK(!fetch_app().run_route(request, response));
        CHECK_EQ(status_type::not_found, response.get_status());
    }

    json_type web_json = json_type::object();
    web_json["static_path_prefix"] = dir;
    fetch_app().load_config_from_json(json_type{{"web", web_json}});

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/missing");

        response_type response;
        CHECK(!fetch_app().run_route(request, response));
        CHECK_EQ(status_type::not_found, response.get_status());
        CHECK_EQ(std::string("not found"),
            json_type::parse(body_of(response)).at("error").get<std::string>());
    }
}

static void test_application_routes()
{
    fetch_app().get_router().add_route(method_type::get, "/cov/ok",
        handler_ok);
    fetch_app().get_router().add_route(method_type::get, "/cov/boom",
        handler_boom);

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/cov/ok");

        response_type response;
        CHECK(fetch_app().run_route(request, response));
        CHECK_EQ(status_type::ok, response.get_status());
        CHECK_EQ(std::string("ok"), body_of(response));
    }

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/cov/boom");

        response_type response;
        CHECK(!fetch_app().run_route(request, response));
        CHECK_EQ(status_type::internal_server_error, response.get_status());
        CHECK_EQ(std::string("internal server error"),
            json_type::parse(body_of(response)).at("error").get<std::string>());
    }
}

static void test_application_registry()
{
    std::shared_ptr<coverage_service> service =
        std::make_shared<coverage_service>();

    fetch_app().register_service<coverage_service>(service);
    CHECK(fetch_app().get_service<coverage_service>() == service);
    CHECK(!fetch_app().get_service<missing_service>());

    std::shared_ptr<coverage_helper> helper =
        std::make_shared<coverage_helper>();

    fetch_app().register_helper<coverage_helper>(helper);
    CHECK(fetch_app().get_helper<coverage_helper>() == helper);
    CHECK(!fetch_app().get_helper<missing_helper>());
}

static void test_application_middleware()
{
    fetch_app().use(std::make_shared<app_test_middleware>());
    fetch_app().use(middleware_base::sptr_type());

    g_app_middleware_hits = 0;

    request_type request;
    request.set_method(method_type::get);
    request.set_target("/cov/ok");

    response_type response;
    CHECK(fetch_app().run_route(request, response));
    CHECK_EQ(1, g_app_middleware_hits);
    CHECK(has_field(response, "X-Coverage", "yes"));
}

static void test_application_schedule_enabled()
{
    fetch_app().load_config_from_json(json_type{
        {"web", json_type{{"schedule_enable", false}}}});
    CHECK(!fetch_app().schedule_enabled());

    fetch_app().load_config_from_json(json_type{
        {"web", json_type::object()}});
    CHECK(fetch_app().schedule_enabled());

    fetch_app().load_config_from_json(json_type{
        {"web", json_type{{"schedule_enable", "no"}}}});
    CHECK(fetch_app().schedule_enabled());
}

static void test_timer_scheduler()
{
    timer_scheduler scheduler;

    CHECK_THROW(scheduler.add_cron("bad cron", []() {}),
        std::runtime_error);

    scheduler.add_cron("0 0 1 1 *", []() {});

    std::atomic<int> scheduled(0);
    std::atomic<int> cron_fired(0);

    scheduler.add_schedule(10, [&scheduled]() {
        scheduled.fetch_add(1);
    });

    scheduler.add_cron("* * * * * *", [&cron_fired]() {
        cron_fired.fetch_add(1);
    });

    std::thread runner([&scheduler]() {
        scheduler.run();
    });

    const auto deadline = std::chrono::steady_clock::now()
        + std::chrono::seconds(3);

    while ( std::chrono::steady_clock::now() < deadline
        && ( scheduled.load() == 0 || cron_fired.load() == 0 ) ) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    scheduler.stop();
    runner.join();

    CHECK(scheduled.load() >= 1);
    CHECK(cron_fired.load() >= 1);
}

int main()
{
    run_test("url", test_url);
    run_test("route_pattern", test_route_pattern);
    run_test("file", test_file);
    run_test("template_render", test_template_render);
    run_test("context_request", test_context_request);
    run_test("context_body", test_context_body);
    run_test("context_response", test_context_response);
    run_test("context_validate", test_context_validate);
    run_test("context_render", test_context_render);
    run_test("router", test_router);
    run_test("application_config", test_application_config);
    run_test("application_static", test_application_static);
    run_test("application_routes", test_application_routes);
    run_test("application_registry", test_application_registry);
    run_test("application_middleware", test_application_middleware);
    run_test("application_schedule_enabled", test_application_schedule_enabled);
    run_test("timer_scheduler", test_timer_scheduler);

    ::rmdir(test_dir().c_str());

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
