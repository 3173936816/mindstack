#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_CONFIG_HPP_

#include <string>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace network
{
namespace detail
{

struct config
{
    std::size_t net_thread_num_;

    std::string ip_;
    std::size_t port_;
    std::size_t header_limit_;
    std::size_t body_limit_;
};

inline bool load_config_from_json(const json_type& jconfig,
    config& out_config, std::string& reason)
{
    if ( !jconfig.is_object() ) {
        reason = "Config must be an object";
        return false;
    }

    if ( !jconfig.contains("network") ) {
        reason = "Missing config key: 'network'";
        return false;
    }

    if ( !jconfig.at("network").is_object() ) {
        reason = "Config key 'network' must be an object";
        return false;
    }

    const json_type& network_config = jconfig.at("network");

    if ( network_config.contains("net_thread_num") ) {
        const json_type& jthread_num = network_config.at("net_thread_num");

        if ( !jthread_num.is_number_unsigned()
            && !jthread_num.is_number_integer() ) {
            reason = "Config key 'network.net_thread_num' must be a positive integer";
            return false;
        }

        long long thread_num = jthread_num.get<long long>();

        if ( thread_num <= 0 ) {
            reason = "Config key 'network.net_thread_num' must be a positive integer";
            return false;
        }

        out_config.net_thread_num_ = static_cast<std::size_t>(thread_num);
    } else {
        // default net thread num 1
        out_config.net_thread_num_ = 1;
    }

    if ( !network_config.contains("http") ) {
        reason = "Missing config key: 'network.http'";
        return false;
    }

    if ( !network_config.at("http").is_object() ) {
        reason = "Config key 'network.http' must be an object";
        return false;
    }

    const json_type& http_config = network_config.at("http");

    if ( http_config.contains("ip") ) {
        if ( !http_config.at("ip").is_string() ) {
            reason = "Config key 'network.http.ip' must be a string";
            return false;
        }

        out_config.ip_ = http_config.at("ip").get<std::string>();
    } else {
        out_config.ip_ = "0.0.0.0";
    }

    if ( http_config.contains("port") ) {
        const json_type& jport = http_config.at("port");

        if ( !jport.is_number_unsigned() && !jport.is_number_integer() ) {
            reason = "Config key 'network.http.port' must be a positive integer";
            return false;
        }

        long long port = jport.get<long long>();

        if ( port <= 0 || port > 65535 ) {
            reason = "Config key 'network.http.port' must be in range 1-65535";
            return false;
        }

        out_config.port_ = static_cast<std::size_t>(port);
    } else {
        out_config.port_ = 5000;
    }

    if ( http_config.contains("header_limit") ) {
        const json_type& jlimit = http_config.at("header_limit");

        if ( !jlimit.is_number_unsigned() && !jlimit.is_number_integer() ) {
            reason = "Config key 'network.http.header_limit' must be a positive integer";
            return false;
        }

        long long limit = jlimit.get<long long>();

        if ( limit <= 0 ) {
            reason = "Config key 'network.http.header_limit' must be a positive integer";
            return false;
        }

        out_config.header_limit_ = static_cast<std::size_t>(limit);
    } else {
        out_config.header_limit_ = 8192;
    }

    if ( http_config.contains("body_limit") ) {
        const json_type& jlimit = http_config.at("body_limit");

        if ( !jlimit.is_number_unsigned() && !jlimit.is_number_integer() ) {
            reason = "Config key 'network.http.body_limit' must be a positive integer";
            return false;
        }

        long long limit = jlimit.get<long long>();

        if ( limit <= 0 ) {
            reason = "Config key 'network.http.body_limit' must be a positive integer";
            return false;
        }

        out_config.body_limit_ = static_cast<std::size_t>(limit);
    } else {
        out_config.body_limit_ = 65536;
    }

    return true;
}

}   // namespace detail
}   // namespace network
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_CONFIG_HPP_
