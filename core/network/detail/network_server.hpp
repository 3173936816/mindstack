#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_

#include <list>
#include <memory>
#include <string>
#include <limits>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <stdexcept>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/util/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/network/detail/network_thread.hpp"

namespace mindstack
{
namespace network
{
namespace detail
{

class network_server :
    private noncopyable
{
public:
    network_server() :
        config_(json_type::object()),
        http_config_(json_type::object()),
        net_thread_num_(1) {}

    void load_config_from_json(const json_type& json)
    {
        const std::string context =
            "network_server::network_server::load_config_from_json";

        util::require_object(json, context);
        config_ = util::require_object(json, "network", context);

        net_thread_num_ = static_cast<int>(util::get_integer_in_range(
            config_, "net_thread_num", 1, 1,
            std::numeric_limits<int>::max(), context));

        http_config_ = util::require_object(config_, "http", context);
        parse_http_config();
    }

    const json_type& get_config() const
    {
        return config_;
    }

    void start()
    {
        if ( config_.empty() ) {
            throw std::runtime_error(
                "network_server::start : network config is not loaded");
        }

        for ( int i = 0; i < net_thread_num_; ++i ) {
            auto net_thread =
                std::make_shared<network_thread>(http_endpoint_, http_config_);
            net_threads_.push_back(net_thread);

            net_thread->start();
        }
    }

    void stop()
    {
        for ( auto iter = net_threads_.begin();
                iter != net_threads_.end(); ++iter ) {
            (*iter)->stop();
        }
    }

private:
    void parse_http_config()
    {
        const std::string context =
            "network_server::network_server::load_config_from_json";

        const std::string ip =
            util::require_string(http_config_, "ip", context);
        const long long port = util::require_integer_in_range(
            http_config_, "port", 1, 65535, context);

        http_endpoint_ = lcy::asio::ip::tcp::endpoint(ip,
            static_cast<std::uint16_t>(port));
    }

private:
    typedef std::shared_ptr<network_thread> network_thread_sptr_type;

    json_type config_;
    json_type http_config_;
    lcy::asio::ip::tcp::endpoint http_endpoint_;

    int net_thread_num_;
    std::list<network_thread_sptr_type> net_threads_;
};

inline network_server& fetch_network_server()
{
    static network_server m;
    return m;
}

}   // namespace detail
}   // namespace network
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_
