#include <cstddef>
#include <string>

#include <lcy/asio/asio.hpp>
#include <lcy/bytra/http/http.hpp>

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"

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

        socket.cancel();
        return;
    }

    last_active_time_ = lcy::asio::steady_timer::clock::now();

    request->remove_fields("X-Peer-Addr");
    request->set_field("X-Peer-Addr", endpoint.to_string());

    auto response = std::make_shared<response_type>();
    MINDSTACK_WEB_RUN_ROUTE(*request, *response);

    send_to_remote(response);

    parser_.reset();
    start_read();
}

void http_connection::send_to_remote(std::shared_ptr<response_type> response)
{
    bool need_start_write = write_buf_.empty();
    write_buf_.push_back(response);

    if ( need_start_write ) {
        auto self = shared_from_this();
        auto& first = write_buf_.front();

        lcy::bytra::http::async_write(socket_, *first, std::bind(
            &http_connection::on_write_func, self, std::placeholders::_1, std::placeholders::_2));
    }
}

void http_connection::on_write_func(lcy::system::error_code ec,
    std::size_t transfered_bytes)
{
    (void)transfered_bytes;

    if ( ec ) {
        MINDSTACK_LOG_WARN("root")
            << "http_connection : write error : " << ec.message();

        socket.cancel();
        return;
    }

    std::shared_ptr<response_type> current;

    if ( !write_buf_.empty() ) {
        current = write_buf_.front();
        write_buf_.pop_front();
    }

    if ( write_buf_.empty() ) {
        return;
    }

    auto self = shared_from_this();
    auto& next = write_buf_.front();

    lcy::bytra::http::async_write(socket_, *next, std::bind(
        &http_connection::on_write_func, self,
            std::placeholders::_1, std::placeholders::_2));
}

}   // namespace detail
}   // namespace network
}   // namespace core
}   // namespace mindstack
