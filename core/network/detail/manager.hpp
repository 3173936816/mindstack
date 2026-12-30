#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_MANAGER_HPP_

#include <list>
#include <memory>
#include <string>
#include <cstddef>
#include <utility>
#include <stdexcept>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/network/detail/config.hpp"
#include "mindstack/core/network/detail/network_thread.hpp"

namespace mindstack
{
namespace network
{
namespace detail
{

class manager :
    private noncopyable
{
private:
    typedef std::shared_ptr<network_thread> network_thread_sptr_type;

private:
    manager() {}

public:
    static manager& instance()
    {
        static manager m;
        return m;
    }

    const config& get_config() const
    {
        return config_;
    }

    void load_from_json(const json_type& jconfig)
    {
        std::string reason;

        if ( !load_config_from_json(jconfig, config_, reason) ) {
            throw std::runtime_error(reason);
        }

        http_endpoint_ = lcy::asio::ip::tcp::endpoint(
            config_.ip_, static_cast<unsigned short>(config_.port_));
    }

    void start()
    {
        for ( std::size_t i = 0; i < config_.net_thread_num_; ++i ) {
            network_thread_sptr_type net_thread =
                std::make_shared<network_thread>(http_endpoint_,
                    config_.header_limit_, config_.body_limit_);

            net_threads_.push_back(net_thread);
            net_thread->start();
        }
    }

    void stop()
    {
        for ( auto& net_thread : net_threads_ ) {
            net_thread->stop();
        }

        net_threads_.clear();
    }

private:
    config config_;
    lcy::asio::ip::tcp::endpoint http_endpoint_;

    std::list<network_thread_sptr_type> net_threads_;
};

}   // namespace detail
}   // namespace network
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_MANAGER_HPP_
