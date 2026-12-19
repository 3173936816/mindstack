#include <cstddef>
#include <string>

#include <lcy/asio/asio.hpp>
#include <lcy/bytra/http/http.hpp>

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/worker/worker.hpp"

namespace mindstack
{
namespace core
{
namespace network
{
namespace detail
{

void http_connection::on_read_func(std::shared_ptr<request_type> request,
    lcy::system::error_code ec, std::size_t transfered_bytes)
{
    (void)transfered_bytes;

    lcy::system::error_code ignored_ec;

    lcy::asio::ip::tcp::endpoint endpoint;
    socket_.remote_endpoint(endpoint, ignored_ec);

    if ( ec ) {
        if ( ec == lcy::asio::error::eof ) {
            MINDSTACK_LOG_DEBUG("root")
                << "http_connection : peer " << endpoint.to_string()
                << " closed";
        } else {
            MINDSTACK_LOG_WARN("root")
                << "http_connection : read error from "
                << endpoint.to_string() << " : " << ec.message();
        }

        socket_.cancel();
        return;
    }

    update_active_time();

    request->remove_fields("X-Peer-Addr");
    request->set_field("X-Peer-Addr", endpoint.to_string());

    auto response = std::make_shared<response_type>();
    auto self = shared_from_this();

    MINDSTACK_WROKER_WORKERS().post(std::bind(
        &http_connection::run_route, self, request, response));

    parser_.reset();
}

void http_connection::run_route(std::shared_ptr<request_type> request,
    std::shared_ptr<response_type> response)
{
    MINDSTACK_WEB_RUN_ROUTE(*request, *response);

    auto self = shared_from_this();

    lcy::asio::post(ioc_, std::bind(
        &http_connection::on_route_done, self, response));
}

void http_connection::on_route_done(std::shared_ptr<response_type> response)
{
    send_to_remote(response);
}

void http_connection::send_to_remote(std::shared_ptr<response_type> response)
{
    update_active_time();

    auto self = shared_from_this();

    lcy::bytra::http::async_write(socket_, *response, std::bind(
        &http_connection::on_write_func, self, response,
            std::placeholders::_1, std::placeholders::_2));
}

void http_connection::on_write_func(std::shared_ptr<response_type> response,
    lcy::system::error_code ec, std::size_t transfered_bytes)
{
    (void)response;
    (void)transfered_bytes;

    if ( ec ) {
        MINDSTACK_LOG_WARN("root")
            << "http_connection : write error : " << ec.message();

        socket_.cancel();
        return;
    }

    update_active_time();

    start_read();
}

}   // namespace detail
}   // namespace network
}   // namespace core
}   // namespace mindstack
