#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_THREAD_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_THREAD_HPP_

#include <string>
#include <thread>
#include <cstddef>
#include <functional>

#include <pthread.h>
#include <lcy/asio/asio.hpp>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/network/detail/http_server.hpp"

namespace mindstack
{
namespace network
{
namespace detail
{

class network_thread :
    private noncopyable
{
public:
    network_thread(const lcy::asio::ip::tcp::endpoint& endpoint,
        std::size_t header_limit, std::size_t body_limit) :
        http_server_(net_context_, endpoint, header_limit, body_limit) {}

    void start()
    {
        thread_ = std::thread([this]() {
            http_server_.start();
            net_context_.run();
        });
    }

    void stop()
    {
        lcy::asio::post(net_context_, [this]() {
            http_server_.stop();
            net_context_.stop();
        });

        if ( thread_.joinable() ) {
            thread_.join();
        }
    }

private:
    lcy::asio::io_context net_context_;
    http_server http_server_;
    std::thread thread_;
};

}   // namespace detail
}   // namespace network
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_THREAD_HPP_
