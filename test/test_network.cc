#include <string>
#include <memory>
#include <thread>
#include <chrono>
#include <cstring>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <curl/curl.h>

#include "test.hpp"
#include "mindstack/core/init/curl/global_init.hpp"
#include "mindstack/core/network/network.hpp"
#include "mindstack/core/network/detail/config.hpp"
#include "mindstack/core/network/detail/http_client.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/log/log.hpp"

namespace
{

bool load_network_config(const mindstack::json_type& json,
    mindstack::network::detail::config& config, std::string& reason)
{
    return mindstack::network::detail::load_config_from_json(
        json, config, reason);
}

bool network_config_fails(const std::string& text)
{
    mindstack::json_type json = mindstack::test::json_parse(text);
    mindstack::network::detail::config config;
    std::string reason;
    return !load_network_config(json, config, reason) && !reason.empty();
}

int reserve_port()
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);

    if ( fd < 0 ) {
        return 0;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;

    if ( ::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ) {
        ::close(fd);
        return 0;
    }

    socklen_t len = sizeof(addr);

    if ( ::getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &len) != 0 ) {
        ::close(fd);
        return 0;
    }

    int port = ntohs(addr.sin_port);
    ::close(fd);
    return port;
}

std::string response_body(const mindstack::http::response_type& response)
{
    const lcy::bytra::flat_buffer& buffer = response.body_container();

    return std::string(static_cast<const char*>(buffer.data()), buffer.size());
}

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

TEST_CASE(network_config)
{
    mindstack::json_type default_json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"),
        default_json));

    mindstack::network::detail::config config;
    std::string reason;
    TEST_ASSERT(load_network_config(default_json, config, reason));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(1));
    TEST_ASSERT_EQ(config.ip_, std::string("0.0.0.0"));
    TEST_ASSERT_EQ(config.port_, std::size_t(5000));
    TEST_ASSERT_EQ(config.header_limit_, std::size_t(8192));
    TEST_ASSERT_EQ(config.body_limit_, std::size_t(65536));

    mindstack::json_type minimal = mindstack::test::json_parse(
        "{\"network\":{\"http\":{}}}");
    TEST_ASSERT(load_network_config(minimal, config, reason));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(1));
    TEST_ASSERT_EQ(config.ip_, std::string("0.0.0.0"));
    TEST_ASSERT_EQ(config.port_, std::size_t(5000));
    TEST_ASSERT_EQ(config.header_limit_, std::size_t(8192));
    TEST_ASSERT_EQ(config.body_limit_, std::size_t(65536));

    mindstack::json_type custom = mindstack::test::json_parse(
        "{\"network\":{\"thread_count\":3,\"http\":{"
        "\"ip\":\"127.0.0.1\",\"port\":6000,"
        "\"header_limit\":1024,\"body_limit\":2048}}}");
    TEST_ASSERT(load_network_config(custom, config, reason));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(3));
    TEST_ASSERT_EQ(config.ip_, std::string("127.0.0.1"));
    TEST_ASSERT_EQ(config.port_, std::size_t(6000));
    TEST_ASSERT_EQ(config.header_limit_, std::size_t(1024));
    TEST_ASSERT_EQ(config.body_limit_, std::size_t(2048));

    TEST_ASSERT(network_config_fails("1"));
    TEST_ASSERT(network_config_fails("{}"));
    TEST_ASSERT(network_config_fails("{\"network\":1}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"thread_count\":0,\"http\":{}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"thread_count\":\"x\",\"http\":{}}}"));
    TEST_ASSERT(network_config_fails("{\"network\":{\"thread_count\":1}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":1}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"ip\":1}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"port\":0}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"port\":65536}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"port\":\"80\"}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"header_limit\":0}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"header_limit\":\"x\"}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"body_limit\":0}}}"));
    TEST_ASSERT(network_config_fails(
        "{\"network\":{\"http\":{\"body_limit\":\"x\"}}}"));
}

TEST_CASE(network_http_client_constructor)
{
    std::shared_ptr<mindstack::network::detail::http_client> client =
        mindstack::network::detail::create_http_client(
            "http://example.com///");
    TEST_ASSERT_EQ(client->get_base_url(),
        std::string("http://example.com"));

    client = mindstack::network::detail::create_http_client("http://a");
    TEST_ASSERT_EQ(client->get_base_url(), std::string("http://a"));

    client = mindstack::network::detail::create_http_client("https://b/");
    TEST_ASSERT_EQ(client->get_base_url(), std::string("https://b"));

    TEST_ASSERT_THROW(
        mindstack::network::detail::http_client(""),
        std::runtime_error);
    TEST_ASSERT_THROW(
        mindstack::network::detail::http_client("ftp://example.com"),
        std::runtime_error);
}

TEST_CASE(network_http_client_failure)
{
    mindstack::init::curl::global_init();

    int port = reserve_port();
    TEST_ASSERT(port > 0);

    std::shared_ptr<mindstack::network::detail::http_client> client =
        mindstack::network::detail::create_http_client(
            "http://127.0.0.1:" + std::to_string(port));

    mindstack::http::request_type request(
        mindstack::http::method_type::get, "/",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type response;

    TEST_ASSERT(!client->call(request, response, 200));
    TEST_ASSERT_EQ(response_body(response), std::string());

    curl_global_cleanup();
}

TEST_CASE(network_server_integration)
{
    configure_disabled_log();
    mindstack::init::curl::global_init();

    std::string static_dir = mindstack::test::temp_path("web_static");
    ::mkdir(static_dir.c_str(), 0755);

    mindstack::json_type web_config = {
        {"web", {
            {"static_path", static_dir},
            {"not_found_page", ""},
            {"cors", mindstack::json_type::object()}
        }}
    };
    mindstack::web::detail::manager::instance().load_from_json(web_config);

    mindstack::web::detail::manager::instance().get_router().add_route(
        mindstack::http::method_type::get, "/__net_ping",
        [](mindstack::web::detail::context& ctx) {
            ctx.set_body("pong");
        });
    mindstack::web::detail::manager::instance().get_router().add_route(
        mindstack::http::method_type::post, "/__net_echo",
        [](mindstack::web::detail::context& ctx) {
            std::string msg = ctx.get_body().value("msg", "");
            ctx.set_body(msg + "|" + ctx.get_request().get_target());
        });

    mindstack::json_type worker_config = mindstack::test::json_parse(
        "{\"worker\":{\"thread_count\":1}}");
    mindstack::worker::detail::manager::instance().load_from_json(
        worker_config);
    mindstack::worker::detail::manager::instance().start();

    int port = reserve_port();
    TEST_ASSERT(port > 0);

    mindstack::json_type network_config = {
        {"network", {
            {"thread_count", 1},
            {"http", {
                {"ip", "127.0.0.1"},
                {"port", port},
                {"header_limit", 8192},
                {"body_limit", 65536}
            }}
        }}
    };
    mindstack::network::detail::manager& net_manager =
        mindstack::network::detail::manager::instance();
    TEST_ASSERT_NO_THROW(net_manager.load_from_json(network_config));
    TEST_ASSERT_EQ(net_manager.get_config().port_, std::size_t(port));
    TEST_ASSERT_NO_THROW(net_manager.start());

    std::shared_ptr<mindstack::network::detail::http_client> client =
        mindstack::network::detail::create_http_client(
            "http://127.0.0.1:" + std::to_string(port));

    mindstack::http::request_type ping_request(
        mindstack::http::method_type::get, "/__net_ping",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type ping_response;
    bool ping_ok = false;

    for ( int i = 0; i < 50 && !ping_ok; ++i ) {
        ping_ok = client->call(ping_request, ping_response, 1000);
        if ( !ping_ok ) {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

    TEST_ASSERT(ping_ok);
    TEST_ASSERT(ping_response.get_status()
        == mindstack::http::status_type::ok);
    TEST_ASSERT_EQ(response_body(ping_response), std::string("pong"));

    auto server_iter = ping_response.get_field("X-Server");

    if ( server_iter != ping_response.field_end() ) {
        TEST_ASSERT_EQ(server_iter->second, std::string("mindstack"));
    }

    mindstack::http::request_type echo_request(
        mindstack::http::method_type::post, "/__net_echo?x=1",
        mindstack::http::version_type::http_1_1);
    echo_request.set_field("Content-Type", "application/json");
    set_request_body(echo_request, "{\"msg\":\"hello\"}");
    mindstack::http::response_type echo_response;
    TEST_ASSERT(client->call(echo_request, echo_response, 2000));
    TEST_ASSERT_EQ(response_body(echo_response),
        std::string("hello|/__net_echo?x=1"));

    mindstack::http::request_type not_found_request(
        mindstack::http::method_type::get, "/__net_missing",
        mindstack::http::version_type::http_1_1);
    mindstack::http::response_type not_found_response;
    TEST_ASSERT(client->call(not_found_request, not_found_response, 2000));
    TEST_ASSERT(not_found_response.get_status()
        == mindstack::http::status_type::not_found);

    net_manager.stop();
    mindstack::worker::detail::manager::instance().stop();

    curl_global_cleanup();
}
