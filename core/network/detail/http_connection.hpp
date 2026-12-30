#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CONNECTION_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CONNECTION_HPP_

#include <memory>
#include <string>
#include <cstddef>
#include <functional>

#include <lcy/asio/asio.hpp>
#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>

#include "mindstack/core/http/http.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace network
{
namespace detail
{

class http_connection :
    private noncopyable,
    public std::enable_shared_from_this<http_connection>
{
public:
    typedef std::shared_ptr<http_connection> sptr_type;

public:
    http_connection(lcy::asio::io_context& ioc,
        std::size_t header_limit, std::size_t body_limit) :
        ioc_(ioc), socket_(ioc)
    {
        parser_.set_header_limit(header_limit);
        parser_.set_body_limit(body_limit);
    }

    void start_read()
    {
        auto self = shared_from_this();
        auto request = std::make_shared<http::request_type>();

        read_buf_.clear();
        parser_.reset();

        lcy::bytra::http::async_read(socket_, read_buf_, parser_, *request,
            std::bind(&http_connection::on_read_func, self,
                request, std::placeholders::_1, std::placeholders::_2));
    }

    lcy::asio::ip::tcp::socket& get_socket()
    {
        return socket_;
    }

    lcy::asio::io_context& get_executor() const
    {
        return ioc_;
    }

private:
    void on_read_func(std::shared_ptr<http::request_type> request,
        lcy::system::error_code ec, std::size_t transferred_bytes);

    void run_route(std::shared_ptr<http::request_type> request,
        std::shared_ptr<http::response_type> response);
    void on_route_done(std::shared_ptr<http::response_type> response);

    void send_to_remote(std::shared_ptr<http::response_type> response);
    void on_write_func(std::shared_ptr<http::response_type> response,
        lcy::system::error_code ec, std::size_t transferred_bytes);

private:
    lcy::asio::io_context& ioc_;
    lcy::asio::ip::tcp::socket socket_;
    http::request_parser_type parser_;

    lcy::bytra::flat_buffer read_buf_;
};

}   // namespace detail
}   // namespace network
}   // namespace mindstack

#include "mindstack/core/network/detail/impl/http_connection.ipp"

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CONNECTION_HPP_
