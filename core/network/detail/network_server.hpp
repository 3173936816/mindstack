#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_NETWORK_SERVER_HPP_

#include <list>
#include <memory>
#include <string>
#include <thread>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <stdexcept>
#include <functional>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/network/detail/http_server.hpp"

namespace mindstack
{
namespace core
{
namespace network
{
namespace detail
{

class net_thread :
    private noncopyable
{
public:
    net_thread(const lcy::asio::ip::tcp::endpoint& endpoint,
        const json_type& config) :
        http_srv_(ioc_, endpoint, config) {}

    void start()
    {
        thread_ = std::thread(std::bind(&net_thread::run, this));
    }

    void wait()
    {
        if ( thread_.joinable() ) {
            thread_.join();
        }
    }

    void stop()
    {
        ioc_.stop();
    }

private:
    void run()
    {
        http_srv_.start();
        ioc_.run();
    }

private:
    lcy::asio::io_context ioc_;
    http_server http_srv_;
    std::thread thread_;
};

class network_server :
    private noncopyable
{
public:
    network_server() :
        config_(json_type::object()),
        net_thread_num_(1),
        http_config_(json_type::object()),
        http_ip_("0.0.0.0"),
        http_port_(8080) {}

    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "network_server::network_server::load_config_from_json : json is not object");
        }

        auto iter = json.find("network");

        if ( iter == json.end() ) {
            config_ = json_type::object();
            net_thread_num_ = 1;
            http_config_ = json_type::object();
            http_ip_ = "0.0.0.0";
            http_port_ = 8080;
            return;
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

        parse_object(config_, "http", http_config_);
        parse_http_config();
    }

    const json_type& get_config() const
    {
        return config_;
    }

    void start()
    {
        lcy::asio::ip::tcp::endpoint endpoint(http_ip_,
            static_cast<std::uint16_t>(http_port_));

        for ( int i = 0; i < net_thread_num_; ++i ) {
            std::shared_ptr<net_thread> worker =
                std::make_shared<net_thread>(endpoint, http_config_);
            net_threads_.push_back(worker);
            worker->start();
        }
    }

    void wait()
    {
        for ( auto iter = net_threads_.begin();
            iter != net_threads_.end(); ++iter ) {
            (*iter)->wait();
        }
    }

    void stop()
    {
        for ( auto iter = net_threads_.begin();
            iter != net_threads_.end(); ++iter ) {
            (*iter)->stop();
        }

        wait();
        net_threads_.clear();
    }

    void run()
    {
        start();
        wait();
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
        http_ip_ = "0.0.0.0";
        http_port_ = 8080;

        auto ip_iter = http_config_.find("ip");

        if ( ip_iter != http_config_.end() ) {
            if ( !ip_iter->is_string() ) {
                throw std::runtime_error(
                    "network_server::network_server::load_config_from_json : 'http.ip' must be a string");
            }

            http_ip_ = ip_iter->get<std::string>();
        }

        auto port_iter = http_config_.find("port");

        if ( port_iter != http_config_.end() ) {
            if ( !port_iter->is_number_integer() ) {
                throw std::runtime_error(
                    "network_server::network_server::load_config_from_json : 'http.port' must be an integer");
            }

            int port = port_iter->get<int>();

            if ( port <= 0 || port > 65535 ) {
                throw std::runtime_error(
                    "network_server::network_server::load_config_from_json : 'http.port' is out of range");
            }

            http_port_ = port;
        }
    }

private:
    json_type config_;
    int net_thread_num_;
    json_type http_config_;
    std::string http_ip_;
    int http_port_;

    std::list<std::shared_ptr<net_thread> > net_threads_;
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
