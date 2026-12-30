#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_SERVER_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_SERVER_HPP_

#include <cstddef>
#include <memory>
#include <functional>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/network/detail/http_connection.hpp"

namespace mindstack
{
namespace network
{
namespace detail
{

class http_server :
    private noncopyable
{
public:
    typedef std::shared_ptr<http_server> sptr_type;

    typedef http_connection connection_type;
    typedef std::shared_ptr<connection_type> connection_sptr_type;

public:
    http_server(lcy::asio::io_context& ioc,
        const lcy::asio::ip::tcp::endpoint& endpoint,
        std::size_t header_limit, std::size_t body_limit) :
        header_limit_(header_limit),
        body_limit_(body_limit),
        stopped_(false),
        ioc_(ioc),
        acceptor_(ioc, endpoint,
            lcy::asio::socket_option::reuse_port(1),
            lcy::asio::socket_option::reuse_address(1)) {}

    void start()
    {
        start_accept();
    }

    void stop()
    {
        stopped_ = true;

        lcy::system::error_code ignored_ec;
        acceptor_.cancel(ignored_ec);
    }

private:
    void start_accept()
    {
        if ( !stopped_ && acceptor_.is_open() ) {
            connection_sptr_type connection =
                std::make_shared<connection_type>(
                    ioc_, header_limit_, body_limit_);

            std::shared_ptr<lcy::asio::ip::tcp::endpoint> endpoint =
                std::make_shared<lcy::asio::ip::tcp::endpoint>();

            acceptor_.async_accept(connection->get_socket(), *endpoint,
                std::bind(&http_server::on_accept_func, this,
                    connection, endpoint, std::placeholders::_1));
        }
    }

    void on_accept_func(connection_sptr_type connection,
        std::shared_ptr<lcy::asio::ip::tcp::endpoint> endpoint,
        lcy::system::error_code ec)
    {
        if ( stopped_ && !acceptor_.is_open() ) {
            return;
        }

        if ( ec ) {
            MINDSTACK_LOG_WARN("root",
                "http_server : accept error : {}", ec.message());
            start_accept();
            return;
        }

        MINDSTACK_LOG_DEBUG("root",
            "http_server : accepted {}", endpoint->to_string());

        connection->start_read();
        start_accept();
    }

private:
    std::size_t header_limit_;
    std::size_t body_limit_;

    bool stopped_;
    lcy::asio::io_context& ioc_;
    lcy::asio::ip::tcp::acceptor acceptor_;
};

}   // namespace detail
}   // namespace network
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_SERVER_HPP_
