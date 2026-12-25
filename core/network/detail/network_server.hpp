#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_

#include <list>
#include <memory>
#include <string>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <stdexcept>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/network/detail/network_thread.hpp"

namespace mindstack
{
namespace core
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
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : json is not object");
        }

        auto iter = json.find("network");

        if ( iter == json.end() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : missing 'network' object");
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : 'network' must be an object");
        }

        config_ = *iter;

        net_thread_num_ = 1;

        auto thread_iter = config_.find("net_thread_num");

        if ( thread_iter != config_.end() ) {
            if ( !thread_iter->is_number_integer() ) {
                throw std::runtime_error(
                    "network_server::network_server::load_config_from_json : 'net_thread_num' must be an integer");
            }

            int thread_num = thread_iter->get<int>();

            if ( thread_num <= 0 ) {
                throw std::runtime_error(
                    "network_server::network_server::load_config_from_json : 'net_thread_num' must be positive");
            }

            net_thread_num_ = thread_num;
        }

        if ( config_.find("http") == config_.end() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : missing 'http' object");
        }

        parse_object(config_, "http", http_config_);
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
    void parse_object(const json_type& cfg,
        const std::string& key, json_type& out) const
    {
        auto iter = cfg.find(key);

        if ( iter == cfg.end() ) {
            out = json_type::object();
            return;
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : '"
                + key + "' must be an object");
        }

        out = *iter;
    }

    void parse_http_config()
    {
        auto ip_iter = http_config_.find("ip");

        if ( ip_iter == http_config_.end() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : missing 'http.ip'");
        }

        if ( !ip_iter->is_string() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : 'http.ip' must be a string");
        }

        std::string ip = ip_iter->get<std::string>();

        auto port_iter = http_config_.find("port");

        if ( port_iter == http_config_.end() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : missing 'http.port'");
        }

        if ( !port_iter->is_number_integer() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : 'http.port' must be an integer");
        }

        int port = port_iter->get<int>();

        if ( port <= 0 || port > 65535 ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : 'http.port' is out of range");
        }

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
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_
