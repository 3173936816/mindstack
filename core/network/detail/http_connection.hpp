#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CONNECTION_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CONNECTION_HPP_

#include <memory>
#include <string>
#include <cstddef>
#include <functional>

#include <lcy/asio/asio.hpp>
#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/types.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace core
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
    http_connection(lcy::asio::io_context& ioc, const json_type& config) :
        ioc_(ioc), socket_(ioc), last_active_time_(0)
    {
        std::size_t header_limit = 8192;
        std::size_t body_limit = 65536;

        if ( config.is_object() ) {
            header_limit = config.value("header_limit", header_limit);
            body_limit = config.value("body_limit", body_limit);
        }

        parser_.set_header_limit(header_limit);
        parser_.set_body_limit(body_limit);
    }

    void start_read()
    {
        auto self = shared_from_this();
        auto request = std::make_shared<request_type>();

        lcy::bytra::http::async_read(socket_, read_buf_, parser_, *request,
            std::bind(&http_connection::on_read_func, self,
                request, std::placeholders::_1, std::placeholders::_2));
    }

    long long get_last_active_time() const
    {
        return last_active_time_;
    }

    lcy::asio::ip::tcp::socket& get_socket()
    {
        return socket_;
    }

    lcy::asio::io_context& get_executer() const
    {
        return ioc_;
    }

private:
    void on_read_func(std::shared_ptr<request_type> request,
        lcy::system::error_code ec, std::size_t transfered_bytes);

    void run_route(std::shared_ptr<request_type> request,
        std::shared_ptr<response_type> response);
    void on_route_done(std::shared_ptr<response_type> response);

    void send_to_remote(std::shared_ptr<response_type> response);
    void on_write_func(std::shared_ptr<response_type> response,
        lcy::system::error_code ec, std::size_t transfered_bytes);

    void update_active_time()
    {
        last_active_time_ = lcy::asio::steady_timer::clock::now();
    }

private:
    lcy::asio::io_context& ioc_;
    lcy::asio::ip::tcp::socket socket_;
    lcy::bytra::http::request_parser<lcy::bytra::flat_buffer> parser_;

    lcy::bytra::flat_buffer read_buf_;

    long long last_active_time_;
};

}   // namespace detail
}   // namespace network
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/network/detail/impl/http_connection.ipp"

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CONNECTION_HPP_
