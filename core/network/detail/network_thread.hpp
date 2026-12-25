#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_THREAD_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_THREAD_HPP_

#include <string>
#include <thread>
#include <cstddef>
#include <functional>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/util/thread_name.hpp"
#include "mindstack/core/network/detail/http_server.hpp"

namespace mindstack
{
namespace core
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
        const json_type& config) :
        http_srv_(ioc_, endpoint, config) {}

    void start()
    {
        thread_ = std::thread([this](){
            ::mindstack::core::util::set_thread_name("network");
            http_srv_.start();
            ioc_.run();
        });
    }

    void stop()
    {
        lcy::asio::post(ioc_, [this](){
            http_srv_.stop();
            ioc_.stop();
        });

        if ( thread_.joinable() ) {
            thread_.join();
        }
    }

private:
    lcy::asio::io_context ioc_;
    http_server http_srv_;
    std::thread thread_;
};

}   // namespace detail
}   // namespace network
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_THREAD_HPP_
