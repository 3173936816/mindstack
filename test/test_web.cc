#include <string>
#include <vector>
#include <memory>
#include <cstring>
#include <unistd.h>
#include <sys/stat.h>

#include "test.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/web/detail/config.hpp"
#include "mindstack/core/web/detail/file.hpp"
#include "mindstack/core/web/detail/render.hpp"
#include "mindstack/core/web/detail/schema.hpp"
#include "mindstack/core/web/detail/radix_router.hpp"
#include "mindstack/core/web/detail/object_registry.hpp"

namespace
{

void set_request_body(mindstack::http::request_type& request,
    const std::string& body)
{
    lcy::bytra::flat_buffer& buffer = request.body_container();
    buffer.clear();

    if ( !body.empty() ) {
        auto view = buffer.prepare(body.size());
        std::memcpy(view.data(), body.data(), body.size());
        buffer.commit(body.size());
    }
}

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

mindstack::json_type web_config(const std::string& static_path,
    const std::string& not_found_page)
{
    return mindstack::json_type{
        {"web", {
            {"static_path", static_path},
            {"not_found_page", not_found_page},
            {"cors", mindstack::json_type::object()}
        }}
    };
}

class trace_middleware : public mindstack::web::detail::middleware_base
{
public:
    trace_middleware(const std::string& tag, bool call_next) :
        tag_(tag), call_next_(call_next) {}

    void handle(mindstack::web::detail::context& ctx,
        next_func_type next) override
    {
        std::string trace = ctx.get_extend().value("trace", "");
        ctx.get_extend()["trace"] = trace + tag_;

        if ( call_next_ ) {
            next();
        } else {
            ctx.set_body("stopped");
        }
    }

private:
    std::string tag_;
    bool call_next_;
};

struct router_test_service_a :
    mindstack::web::detail::service_base<router_test_service_a>
{
};

struct router_test_service_b :
    mindstack::web::detail::service_base<router_test_service_b>
{
};

struct router_test_helper_a :
    mindstack::web::detail::helper_base<router_test_helper_a>
{
};

}

MINDSTACK_WEB_CONTROLLER_DEFINE(test_macro_controller)
{
public:
    MINDSTACK_WEB_CONTROLLER_HANDLER(ping)
    {
        ctx.set_body("macro pong");
    }
};

MINDSTACK_WEB_CONTROLLER_REGISTER(mindstack::http::method_type::get,
    "/__macro_ping", test_macro_controller::ping);

MINDSTACK_WEB_MIDDLEWARE_DEFINE(test_macro_middleware)
{
    ctx.get_response().set_field("X-Macro-Middleware", "yes");
    next();
}

MINDSTACK_WEB_MIDDLEWARE_USE(test_macro_middleware, 70);

MINDSTACK_WEB_SERVICE_DEFINE(test_macro_service)
{
};

MINDSTACK_WEB_SERVICE_REGISTER(test_macro_service);

MINDSTACK_WEB_HELPER_DEFINE(test_macro_helper)
{
};

MINDSTACK_WEB_HELPER_REGISTER(test_macro_helper);

TEST_CASE(web_config)
{
    mindstack::json_type default_json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"),
        default_json));

    mindstack::web::detail::config config;
    std::string reason;
    TEST_ASSERT(mindstack::web::detail::load_config_from_json(
        default_json, config, reason));
    TEST_ASSERT_EQ(config.static_path_, std::string("app/public"));
    TEST_ASSERT_EQ(config.not_found_page_,
        std::string("app/public/404.html"));
    TEST_ASSERT(config.cors_.is_object());

    mindstack::json_type custom = mindstack::test::json_parse(
        "{\"web\":{\"static_path\":\"pub\",\"not_found_page\":\"404.html\","
        "\"cors\":{\"enable\":true}}}");
    TEST_ASSERT(mindstack::web::detail::load_config_from_json(
        custom, config, reason));
    TEST_ASSERT_EQ(config.static_path_, std::string("pub"));
    TEST_ASSERT_EQ(config.not_found_page_, std::string("404.html"));
    TEST_ASSERT(config.cors_.value("enable", false));

    mindstack::json_type minimal = mindstack::test::json_parse("{\"web\":{}}");
    TEST_ASSERT(mindstack::web::detail::load_config_from_json(
        minimal, config, reason));
    TEST_ASSERT_EQ(config.static_path_, std::string("app/public"));
    TEST_ASSERT_EQ(config.not_found_page_, std::string());
    TEST_ASSERT(config.cors_.is_object());

    mindstack::json_type bad = mindstack::test::json_parse("1");
    TEST_ASSERT(!mindstack::web::detail::load_config_from_json(
        bad, config, reason) && !reason.empty());
    bad = mindstack::test::json_parse("{}");
    TEST_ASSERT(!mindstack::web::detail::load_config_from_json(
        bad, config, reason));
    bad = mindstack::test::json_parse("{\"web\":1}");
    TEST_ASSERT(!mindstack::web::detail::load_config_from_json(
        bad, config, reason));
    bad = mindstack::test::json_parse("{\"web\":{\"static_path\":1}}");
    TEST_ASSERT(!mindstack::web::detail::load_config_from_json(
        bad, config, reason));
    bad = mindstack::test::json_parse("{\"web\":{\"not_found_page\":1}}");
    TEST_ASSERT(!mindstack::web::detail::load_config_from_json(
        bad, config, reason));
    bad = mindstack::test::json_parse("{\"web\":{\"cors\":1}}");
    TEST_ASSERT(!mindstack::web::detail::load_config_from_json(
        bad, config, reason));
}

TEST_CASE(web_object_registry)
{
    typedef mindstack::web::detail::object_registry<router_test_service_a>
        registry_a;
    typedef mindstack::web::detail::object_registry<router_test_service_b>
        registry_b;

    TEST_ASSERT_EQ(registry_a::id(), registry_a::id());
    TEST_ASSERT(registry_a::id() != registry_b::id());

    router_test_service_a service;
    TEST_ASSERT_EQ(service.get_id(), registry_a::id());
}

TEST_CASE(web_schema)
{
    mindstack::json_type rule = mindstack::test::json_parse(
        "{\"type\":\"object\",\"properties\":{\"name\":{\"type\":\"string\"}},"
        "\"required\":[\"name\"]}");
    mindstack::json_type valid = mindstack::test::json_parse(
        "{\"name\":\"tom\"}");
    mindstack::json_type invalid = mindstack::test::json_parse(
        "{\"name\":1}");

    std::string reason;
    TEST_ASSERT(mindstack::web::detail::validate_schema(
        rule, valid, reason));
    TEST_ASSERT(!mindstack::web::detail::validate_schema(
        rule, invalid, reason));
    TEST_ASSERT(!reason.empty());

    mindstack::json_type bad_rule = mindstack::test::json_parse(
        "{\"type\":\"not-a-type\"}");
    std::string bad_reason;
    TEST_ASSERT(!mindstack::web::detail::validate_schema(
        bad_rule, valid, bad_reason));
    TEST_ASSERT(!bad_reason.empty());
}

TEST_CASE(web_render)
{
    std::string template_path =
        mindstack::test::temp_path("render_test.tpl");
    std::string source =
        "Hello {{name}}! {{#flag}}yes{{/flag}} "
        "{{#items}}[{{.}}]{{/items}} num={{num}} f={{fnum}} "
        "{{#users}}({{name}}){{/users}} {{#empty}}BADFALSE{{/empty}} "
        "{{#nothing}}BADNULL{{/nothing}}";
    TEST_ASSERT(mindstack::test::write_text_file(template_path, source));

    mindstack::json_type data = mindstack::test::json_parse(
        "{\"name\":\"tom\",\"flag\":true,\"items\":[\"a\",\"b\"],"
        "\"num\":7,\"fnum\":1.5,\"users\":[{\"name\":\"u1\"},"
        "{\"name\":\"u2\"}],\"empty\":false,\"nothing\":null}");

    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/",
        mindstack::http::version_type::http_1_0);
    mindstack::http::response_type response;

    TEST_ASSERT(mindstack::web::detail::render(
        request, response, template_path, data));
    std::string body = response_body(response);
    TEST_ASSERT(response.get_status() == mindstack::http::status_type::ok);
    TEST_ASSERT(response.get_version()
        == mindstack::http::version_type::http_1_0);
    TEST_ASSERT_EQ(response_header(response, "Content-Type"),
        std::string("text/html; charset=utf-8"));
    TEST_ASSERT(body.find("Hello tom! yes") != std::string::npos);
    TEST_ASSERT(body.find("[a][b]") != std::string::npos);
    TEST_ASSERT(body.find("num=7 f=1.5") != std::string::npos);
    TEST_ASSERT(body.find("(u1)(u2)") != std::string::npos);
    TEST_ASSERT(body.find("BAD") == std::string::npos);

    std::string missing_path =
        mindstack::test::temp_path("missing_render.tpl");
    mindstack::http::response_type missing_response;
    TEST_ASSERT(!mindstack::web::detail::render(
        request, missing_response, missing_path, data));
    TEST_ASSERT(missing_response.get_status()
        == mindstack::http::status_type::internal_server_error);
    TEST_ASSERT(response_body(missing_response).find("cannot open")
        != std::string::npos);

    std::string invalid_path =
        mindstack::test::temp_path("invalid_render.tpl");
    TEST_ASSERT(mindstack::test::write_text_file(invalid_path, "{{#a}}"));
    mindstack::http::response_type invalid_response;
    TEST_ASSERT(!mindstack::web::detail::render(
        request, invalid_response, invalid_path, data));
    TEST_ASSERT(response_body(invalid_response).find("invalid template")
        != std::string::npos);

    mindstack::http::response_type catch_response;
    std::string invalid_json_template =
        mindstack::test::temp_path("invalid_render_types.tpl");
    TEST_ASSERT(mindstack::test::write_text_file(
        invalid_json_template, "{{name}}"));
    mindstack::json_type scalar_data = mindstack::json_type(1.25);
    mindstack::json_type object_data = mindstack::test::json_parse(
        "{\"name\":1.25}");
    TEST_ASSERT(mindstack::web::detail::render(
        request, catch_response, invalid_json_template, object_data));
    TEST_ASSERT(response_body(catch_response).find("1.25")
        != std::string::npos);
    (void)scalar_data;
}

TEST_CASE(web_file)
{
    std::string dir = mindstack::test::temp_path("web_static");
    ::mkdir(dir.c_str(), 0755);

    std::string html_path = dir + "/index.html";
    std::string css_path = dir + "/style.CSS";
    std::string txt_path = dir + "/note.txt";
    TEST_ASSERT(mindstack::test::write_text_file(html_path, "<h1>hi</h1>"));
    TEST_ASSERT(mindstack::test::write_text_file(css_path, "body{}"));
    TEST_ASSERT(mindstack::test::write_text_file(txt_path, "note"));

    std::string content;
    TEST_ASSERT(mindstack::web::detail::read_file(html_path, content));
    TEST_ASSERT_EQ(content, std::string("<h1>hi</h1>"));
    TEST_ASSERT(!mindstack::web::detail::read_file(
        dir + "/missing.txt", content));

    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.html"),
        std::string("text/html; charset=utf-8"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.htm"),
        std::string("text/html; charset=utf-8"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("A.CSS"),
        std::string("text/css; charset=utf-8"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.js"),
        std::string("application/javascript; charset=utf-8"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.json"),
        std::string("application/json; charset=utf-8"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.txt"),
        std::string("text/plain; charset=utf-8"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.svg"),
        std::string("image/svg+xml"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.png"),
        std::string("image/png"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.jpg"),
        std::string("image/jpeg"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.jpeg"),
        std::string("image/jpeg"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.gif"),
        std::string("image/gif"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.ico"),
        std::string("image/x-icon"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.woff"),
        std::string("font/woff"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.woff2"),
        std::string("font/woff2"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("a.bin"),
        std::string("application/octet-stream"));
    TEST_ASSERT_EQ(mindstack::web::detail::mime_type("noext"),
        std::string("application/octet-stream"));

    mindstack::web::detail::config cfg;
    cfg.static_path_ = dir;
    std::string resolved;
    TEST_ASSERT(mindstack::web::detail::resolve_static_file(
        cfg, "/", resolved));
    TEST_ASSERT_EQ(resolved, html_path);
    TEST_ASSERT(mindstack::web::detail::resolve_static_file(
        cfg, "/note.txt", resolved));
    TEST_ASSERT_EQ(resolved, txt_path);
    TEST_ASSERT(mindstack::web::detail::resolve_static_file(
        cfg, "/sub/", resolved));
    TEST_ASSERT_EQ(resolved, dir + "/sub/index.html");
    TEST_ASSERT(!mindstack::web::detail::resolve_static_file(
        cfg, "/../secret", resolved));
    TEST_ASSERT(!mindstack::web::detail::resolve_static_file(
        cfg, "/%2e%2e/secret", resolved));

    mindstack::web::detail::config empty_cfg;
    TEST_ASSERT(!mindstack::web::detail::resolve_static_file(
        empty_cfg, "/index.html", resolved));

    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/index.html",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type response;
    mindstack::web::detail::context ctx(request, response);
    TEST_ASSERT(mindstack::web::detail::serve_static_file(ctx, cfg));
    TEST_ASSERT_EQ(response_body(response), std::string("<h1>hi</h1>"));
    TEST_ASSERT_EQ(response_header(response, "Content-Type"),
        std::string("text/html; charset=utf-8"));

    mindstack::http::request_type missing_request(
        mindstack::http::method_type::get, "/none.html",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type missing_response;
    mindstack::web::detail::context missing_ctx(
        missing_request, missing_response);
    TEST_ASSERT(!mindstack::web::detail::serve_static_file(
        missing_ctx, cfg));

    mindstack::web::detail::config not_found_cfg;
    mindstack::http::response_type json_404;
    mindstack::http::request_type request_404;
    mindstack::web::detail::context ctx_404(request_404, json_404);
    mindstack::web::detail::write_not_found_page(ctx_404, not_found_cfg);
    TEST_ASSERT(json_404.get_status()
        == mindstack::http::status_type::not_found);
    TEST_ASSERT(response_body(json_404).find("not found")
        != std::string::npos);

    std::string page_path = dir + "/404.html";
    TEST_ASSERT(mindstack::test::write_text_file(page_path, "custom 404"));
    not_found_cfg.not_found_page_ = page_path;
    mindstack::http::response_type html_404;
    mindstack::http::request_type request_404_html;
    mindstack::web::detail::context ctx_404_html(
        request_404_html, html_404);
    mindstack::web::detail::write_not_found_page(ctx_404_html, not_found_cfg);
    TEST_ASSERT_EQ(response_body(html_404), std::string("custom 404"));
    TEST_ASSERT_EQ(response_header(html_404, "Content-Type"),
        std::string("text/html; charset=utf-8"));
}

TEST_CASE(web_context)
{
    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/hello?x=1&y=two",
        mindstack::http::version_type::http_1_0);
    request.set_field("Cookie", "a=1; b=\"two\"");
    mindstack::http::response_type response;
    mindstack::web::detail::context ctx(request, response);

    TEST_ASSERT_EQ(ctx.get_path(), std::string("/hello"));
    TEST_ASSERT_EQ(ctx.get_query()["x"].get<std::string>(),
        std::string("1"));
    TEST_ASSERT_EQ(ctx.get_query()["y"].get<std::string>(),
        std::string("two"));
    TEST_ASSERT(response.get_version()
        == mindstack::http::version_type::http_1_0);
    TEST_ASSERT(ctx.get_cookie("a") == std::string("1"));
    TEST_ASSERT(ctx.get_cookie("b") == std::string("two"));
    TEST_ASSERT(ctx.get_cookie("missing") == std::string());
    TEST_ASSERT(ctx.get_cookies().is_object());

    mindstack::json_type params = mindstack::test::json_parse("{\"id\":5}");
    ctx.set_params(params);
    TEST_ASSERT_EQ(ctx.get_params()["id"].get<int>(), 5);
    ctx.get_extend()["k"] = "v";
    TEST_ASSERT_EQ(ctx.get_extend()["k"].get<std::string>(),
        std::string("v"));

    ctx.set_content_type("text/plain");
    ctx.set_body("plain body");
    TEST_ASSERT_EQ(response_header(response, "Content-Type"),
        std::string("text/plain"));
    TEST_ASSERT_EQ(response_body(response), std::string("plain body"));
    ctx.set_status(mindstack::http::status_type::created);
    TEST_ASSERT(response.get_status()
        == mindstack::http::status_type::created);
    ctx.set_json_body(mindstack::json_type{{"ok", true}});
    TEST_ASSERT_EQ(response_header(response, "Content-Type"),
        std::string("application/json; charset=utf-8"));
    TEST_ASSERT(response_body(response).find("\"ok\"")
        != std::string::npos);

    mindstack::http::request_type json_request(
        mindstack::http::method_type::post, "/body",
        mindstack::http::version_type::http_1_1);
    json_request.set_field("Content-Type", "application/json");
    set_request_body(json_request, "{\"name\":\"tom\",\"age\":2}");
    mindstack::http::response_type json_response;
    mindstack::web::detail::context json_ctx(json_request, json_response);
    TEST_ASSERT_EQ(json_ctx.get_body()["name"].get<std::string>(),
        std::string("tom"));
    set_request_body(json_request, "{\"name\":\"changed\"}");
    TEST_ASSERT_EQ(json_ctx.get_body()["name"].get<std::string>(),
        std::string("tom"));

    mindstack::http::request_type form_request(
        mindstack::http::method_type::post, "/body",
        mindstack::http::version_type::http_1_1);
    form_request.set_field("Content-Type",
        "application/x-www-form-urlencoded");
    set_request_body(form_request, "k=v&n=hello%20world");
    mindstack::http::response_type form_response;
    mindstack::web::detail::context form_ctx(form_request, form_response);
    TEST_ASSERT_EQ(form_ctx.get_body()["n"].get<std::string>(),
        std::string("hello world"));

    mindstack::http::request_type bad_request(
        mindstack::http::method_type::post, "/body",
        mindstack::http::version_type::http_1_1);
    bad_request.set_field("Content-Type", "application/json");
    set_request_body(bad_request, "{bad");
    mindstack::http::response_type bad_response;
    mindstack::web::detail::context bad_ctx(bad_request, bad_response);
    TEST_ASSERT(bad_ctx.get_body().is_object());
    TEST_ASSERT(bad_ctx.get_body().empty());

    mindstack::http::request_type empty_request(
        mindstack::http::method_type::post, "/body",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type empty_response;
    mindstack::web::detail::context empty_ctx(empty_request, empty_response);
    TEST_ASSERT(empty_ctx.get_body().is_object());
    TEST_ASSERT(empty_ctx.get_body().empty());

    mindstack::http::request_type validate_request(
        mindstack::http::method_type::post, "/validate?q=query",
        mindstack::http::version_type::http_1_1);
    validate_request.set_field("Content-Type", "application/json");
    set_request_body(validate_request, "{\"b\":\"body\"}");
    mindstack::http::response_type validate_response;
    mindstack::web::detail::context validate_ctx(
        validate_request, validate_response);
    validate_ctx.set_params(
        mindstack::test::json_parse("{\"p\":\"param\"}"));
    mindstack::json_type rule = mindstack::test::json_parse(
        "{\"type\":\"object\",\"properties\":{"
        "\"p\":{\"type\":\"string\"},\"q\":{\"type\":\"string\"},"
        "\"b\":{\"type\":\"string\"}},"
        "\"required\":[\"p\",\"q\",\"b\"]}");
    TEST_ASSERT(validate_ctx.validate(rule));

    mindstack::http::request_type invalid_request(
        mindstack::http::method_type::post, "/validate?q=query",
        mindstack::http::version_type::http_1_1);
    invalid_request.set_field("Content-Type", "application/json");
    set_request_body(invalid_request, "{\"b\":1}");
    mindstack::http::response_type invalid_response;
    mindstack::web::detail::context invalid_ctx(
        invalid_request, invalid_response);
    invalid_ctx.set_params(
        mindstack::test::json_parse("{\"p\":\"param\"}"));
    TEST_ASSERT(!invalid_ctx.validate(rule));
    TEST_ASSERT(invalid_response.get_status()
        == mindstack::http::status_type::bad_request);
    TEST_ASSERT(response_body(invalid_response).find("invalid request")
        != std::string::npos);

    std::string template_path =
        mindstack::test::temp_path("context_render.tpl");
    TEST_ASSERT(mindstack::test::write_text_file(
        template_path, "Hi {{name}}"));
    TEST_ASSERT(validate_ctx.render_file(
        template_path, mindstack::json_type{{"name", "tom"}}));
    TEST_ASSERT_EQ(response_body(validate_response), std::string("Hi tom"));

    char old_cwd[4096];
    TEST_ASSERT(::getcwd(old_cwd, sizeof(old_cwd)) != 0);
    TEST_ASSERT(::chdir(MINDSTACK_SOURCE_DIR) == 0);
    mindstack::http::request_type view_request(
        mindstack::http::method_type::get, "/",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type view_response;
    mindstack::web::detail::context view_ctx(view_request, view_response);
    bool rendered = view_ctx.render("home.tpl",
        mindstack::json_type{{"name", "mindstack"}, {"version", "0.1.0"}});
    TEST_ASSERT(::chdir(old_cwd) == 0);
    TEST_ASSERT(rendered);
    TEST_ASSERT(response_body(view_response).find("Welcome to mindstack!")
        != std::string::npos);
}

TEST_CASE(web_radix_router)
{
    mindstack::web::detail::radix_router router;

    router.add_route(mindstack::http::method_type::get, "/static",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("static");
        });
    router.add_route(mindstack::http::method_type::get, "/user/:id",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body(ctx.get_params()["id"].get<std::string>());
        });
    router.add_route(mindstack::http::method_type::get, "/user/me",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("me");
        });
    router.add_route(mindstack::http::method_type::get, "/item/:cat/:id",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body(ctx.get_params()["cat"].get<std::string>()
                + ":" + ctx.get_params()["id"].get<std::string>());
        });
    router.add_route(mindstack::http::method_type::get, "/files/*path",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body(ctx.get_params()["path"].get<std::string>());
        });
    router.add_route(mindstack::http::method_type::get, "/raw/*",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body(ctx.get_params()["path"].get<std::string>());
        });
    router.add_route(mindstack::http::method_type::post, "/method",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("post");
        });

    router.add_route(mindstack::http::method_type::get, "/trace",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body(ctx.get_extend().value("trace", ""));
        },
        {
            std::make_shared<trace_middleware>("1", true),
            std::make_shared<trace_middleware>("2", true)
        });
    router.add_route(mindstack::http::method_type::get, "/stop",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("handler");
        },
        {
            std::make_shared<trace_middleware>("stop", false)
        });

    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/static",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type response;
    mindstack::web::detail::context ctx(request, response);
    TEST_ASSERT(router.route(ctx));
    TEST_ASSERT_EQ(response_body(response), std::string("static"));

    mindstack::http::request_type param_request(
        mindstack::http::method_type::get, "/user/a%20b/",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type param_response;
    mindstack::web::detail::context param_ctx(param_request, param_response);
    TEST_ASSERT(router.route(param_ctx));
    TEST_ASSERT_EQ(response_body(param_response), std::string("a b"));

    mindstack::http::request_type me_request(
        mindstack::http::method_type::get, "/user/me",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type me_response;
    mindstack::web::detail::context me_ctx(me_request, me_response);
    TEST_ASSERT(router.route(me_ctx));
    TEST_ASSERT_EQ(response_body(me_response), std::string("me"));

    mindstack::http::request_type item_request(
        mindstack::http::method_type::get, "/item/books/9",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type item_response;
    mindstack::web::detail::context item_ctx(item_request, item_response);
    TEST_ASSERT(router.route(item_ctx));
    TEST_ASSERT_EQ(response_body(item_response), std::string("books:9"));

    mindstack::http::request_type wild_request(
        mindstack::http::method_type::get, "/files/a/b/c",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type wild_response;
    mindstack::web::detail::context wild_ctx(wild_request, wild_response);
    TEST_ASSERT(router.route(wild_ctx));
    TEST_ASSERT_EQ(response_body(wild_response), std::string("a/b/c"));

    mindstack::http::request_type empty_wild_request(
        mindstack::http::method_type::get, "/raw",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type empty_wild_response;
    mindstack::web::detail::context empty_wild_ctx(
        empty_wild_request, empty_wild_response);
    TEST_ASSERT(router.route(empty_wild_ctx));
    TEST_ASSERT_EQ(response_body(empty_wild_response), std::string(""));

    mindstack::http::request_type method_request(
        mindstack::http::method_type::delete_, "/method",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type method_response;
    mindstack::web::detail::context method_ctx(
        method_request, method_response);
    TEST_ASSERT(!router.route(method_ctx));

    mindstack::http::request_type post_request(
        mindstack::http::method_type::post, "/method",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type post_response;
    mindstack::web::detail::context post_ctx(post_request, post_response);
    TEST_ASSERT(router.route(post_ctx));
    TEST_ASSERT_EQ(response_body(post_response), std::string("post"));

    mindstack::http::request_type missing_request(
        mindstack::http::method_type::get, "/missing",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type missing_response;
    mindstack::web::detail::context missing_ctx(
        missing_request, missing_response);
    TEST_ASSERT(!router.route(missing_ctx));

    mindstack::http::request_type trace_request(
        mindstack::http::method_type::get, "/trace",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type trace_response;
    mindstack::web::detail::context trace_ctx(trace_request, trace_response);
    TEST_ASSERT(router.route(trace_ctx));
    TEST_ASSERT_EQ(response_body(trace_response), std::string("12"));

    mindstack::http::request_type stop_request(
        mindstack::http::method_type::get, "/stop",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type stop_response;
    mindstack::web::detail::context stop_ctx(stop_request, stop_response);
    TEST_ASSERT(router.route(stop_ctx));
    TEST_ASSERT_EQ(response_body(stop_response), std::string("stopped"));

    mindstack::web::detail::radix_router overwrite_router;
    overwrite_router.add_route(mindstack::http::method_type::get, "/same",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("first");
        });
    overwrite_router.add_route(mindstack::http::method_type::get, "/same",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("second");
        });
    mindstack::http::request_type same_request(
        mindstack::http::method_type::get, "/same",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type same_response;
    mindstack::web::detail::context same_ctx(same_request, same_response);
    TEST_ASSERT(overwrite_router.route(same_ctx));
    TEST_ASSERT_EQ(response_body(same_response), std::string("second"));
}

TEST_CASE(web_manager)
{
    mindstack::web::detail::manager& manager =
        mindstack::web::detail::manager::instance();

    TEST_ASSERT_THROW(
        manager.load_from_json(mindstack::test::json_parse("1")),
        std::runtime_error);

    std::string static_dir = mindstack::test::temp_path("web_static");
    ::mkdir(static_dir.c_str(), 0755);
    std::string file_path = static_dir + "/file.txt";
    TEST_ASSERT(mindstack::test::write_text_file(file_path, "static data"));
    mindstack::json_type config = web_config(static_dir, "");
    TEST_ASSERT_NO_THROW(manager.load_from_json(config));
    TEST_ASSERT_EQ(manager.get_config().static_path_, static_dir);

    TEST_ASSERT_EQ(manager.register_service<
        router_test_service_a>(std::shared_ptr<router_test_service_a>()), -1);
    std::shared_ptr<router_test_service_a> service_a =
        std::make_shared<router_test_service_a>();
    TEST_ASSERT_EQ(manager.register_service(service_a), 0);
    TEST_ASSERT(manager.get_service<router_test_service_a>() == service_a);
    TEST_ASSERT(!manager.get_service<router_test_service_b>());

    TEST_ASSERT_EQ(manager.register_helper<
        router_test_helper_a>(std::shared_ptr<router_test_helper_a>()), -1);
    std::shared_ptr<router_test_helper_a> helper_a =
        std::make_shared<router_test_helper_a>();
    TEST_ASSERT_EQ(manager.register_helper(helper_a), 0);
    TEST_ASSERT(manager.get_helper<router_test_helper_a>() == helper_a);

    TEST_ASSERT_EQ(manager.use(
        std::shared_ptr<mindstack::web::detail::middleware_base>()), -1);

    manager.use(std::make_shared<trace_middleware>("a", true), 50);
    manager.use(std::make_shared<trace_middleware>("b", true), 40);

    manager.get_router().add_route(mindstack::http::method_type::get,
        "/__manager_order",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body(ctx.get_extend().value("trace", ""));
        });
    manager.get_router().add_route(mindstack::http::method_type::get,
        "/__manager_throw",
        [](mindstack::web::detail::context& ctx) {
            (void)ctx;
            throw std::runtime_error("handler boom");
        });

    mindstack::http::request_type order_request(
        mindstack::http::method_type::get, "/__manager_order",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type order_response;
    TEST_ASSERT(manager.run_route(order_request, order_response));
    TEST_ASSERT_EQ(response_body(order_response), std::string("ba"));

    mindstack::http::request_type macro_request(
        mindstack::http::method_type::get, "/__macro_ping",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type macro_response;
    TEST_ASSERT(manager.run_route(macro_request, macro_response));
    TEST_ASSERT_EQ(response_body(macro_response), std::string("macro pong"));
    TEST_ASSERT_EQ(response_header(
        macro_response, "X-Macro-Middleware"), std::string("yes"));

    TEST_ASSERT(bool(manager.get_service<test_macro_service>()));
    TEST_ASSERT(bool(manager.get_helper<test_macro_helper>()));

    mindstack::http::request_type static_request(
        mindstack::http::method_type::get, "/file.txt",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type static_response;
    TEST_ASSERT(!manager.run_route(static_request, static_response));
    TEST_ASSERT_EQ(response_body(static_response),
        std::string("static data"));

    mindstack::http::request_type not_found_request(
        mindstack::http::method_type::get, "/not_found_resource",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type not_found_response;
    TEST_ASSERT(!manager.run_route(
        not_found_request, not_found_response));
    TEST_ASSERT(not_found_response.get_status()
        == mindstack::http::status_type::not_found);
    TEST_ASSERT(response_body(not_found_response).find("not found")
        != std::string::npos);

    mindstack::http::request_type throw_request(
        mindstack::http::method_type::get, "/__manager_throw",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type throw_response;
    TEST_ASSERT(!manager.run_route(throw_request, throw_response));
    TEST_ASSERT(throw_response.get_status()
        == mindstack::http::status_type::internal_server_error);
    TEST_ASSERT(response_body(throw_response).find(
        "internal server error") != std::string::npos);
}
