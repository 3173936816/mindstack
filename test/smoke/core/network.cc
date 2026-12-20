#include <string>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/network/network.hpp"

using namespace mindstack::core;
using namespace mindstack::core::web;
using namespace mindstack::core::network;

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

MINDSTACK_WEB_DEFINE_CONTROLLER(network_client_controller)
{
public:
    MINDSTACK_WEB_DEFINE_HANDLER(ping)
    {
        ctx.set_json_body(json_type{{"pong", true}});
    }

    MINDSTACK_WEB_DEFINE_HANDLER(echo)
    {
        json_type body = ctx.get_body();
        auto iter = ctx.get_request().get_field("X-Test");
        std::string header = iter != ctx.get_request().field_end()
            ? iter->second : std::string();

        ctx.set_status(status_type::created);
        ctx.set_json_body(json_type{
            {"id", body.value("id", 0)},
            {"header", header}
        });
    }
};

static int pick_free_port()
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);

    if ( fd < 0 ) {
        return -1;
    }

    struct sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(0);

    if ( ::bind(fd, reinterpret_cast<struct sockaddr*>(&address),
            sizeof(address)) != 0 ) {
        ::close(fd);
        return -1;
    }

    socklen_t length = sizeof(address);

    if ( ::getsockname(fd, reinterpret_cast<struct sockaddr*>(&address),
            &length) != 0 ) {
        ::close(fd);
        return -1;
    }

    int port = ntohs(address.sin_port);
    ::close(fd);
    return port;
}

static std::string body_of(response_type& response)
{
    const lcy::bytra::flat_buffer& buffer = response.body_container();

    if ( buffer.size() == 0 ) {
        return std::string();
    }

    return std::string(
        static_cast<const char*>(buffer.data()), buffer.size());
}

int main()
{
    int port = pick_free_port();

    if ( port <= 0 ) {
        return 1;
    }

    MINDSTACK_WEB_APPLICATION().load_config_from_json(
        json_type{{"web", json_type::object()}});
    MINDSTACK_WEB_REGISTER_CONTROLLER(network_client_controller,
        method_type::get, "/ping", ping);
    MINDSTACK_WEB_REGISTER_CONTROLLER(network_client_controller,
        method_type::post, "/echo", echo);

    MINDSTACK_WROKER_WORKERS().load_config_from_json(
        json_type{{"worker", json_type{{"worker_thread_num", 2}}}});
    MINDSTACK_WROKER_WORKERS().start();

    MINDSTACK_NETWORK_SERVER().load_config_from_json(
        json_type{{"network", json_type{
            {"net_thread_num", 1},
            {"http", json_type{
                {"ip", "127.0.0.1"},
                {"port", port}
            }}
        }}});
    MINDSTACK_NETWORK_SERVER().start();

    std::string base_url = "http://127.0.0.1:" + std::to_string(port);
    auto client = MINDSTACK_NETWORK_CREATE_CLIENT(base_url);

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/ping");

        response_type response;
        CHECK(client->call(request, response, 2000));
        CHECK(response.get_status() == status_type::ok);
        CHECK(body_of(response).find("\"pong\"") != std::string::npos);
    }

    {
        std::string payload = "{\"id\":7}";
        request_type request;
        request.set_method(method_type::post);
        request.set_target("/echo");
        request.set_field("Content-Type", "application/json");
        request.set_field("X-Test", "hello");

        lcy::bytra::flat_buffer& buffer = request.body_container();
        auto view = buffer.prepare(payload.size());
        std::memcpy(view.data(), payload.data(), payload.size());
        buffer.commit(payload.size());

        response_type response;
        CHECK(client->call(request, response, 2000));
        CHECK(response.get_status() == status_type::created);
        CHECK(body_of(response).find("\"id\":7") != std::string::npos);
    }

    MINDSTACK_NETWORK_SERVER().stop();

    {
        request_type request;
        request.set_method(method_type::get);
        request.set_target("/ping");

        response_type response;
        CHECK(!client->call(request, response, 500));
        CHECK(body_of(response).empty());
    }

    MINDSTACK_WROKER_WORKERS().stop();

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 2;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
