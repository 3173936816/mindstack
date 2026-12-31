#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_CONFIG_HPP_

#include <string>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace db
{
namespace redis
{
namespace detail
{

struct config
{
    bool enable_;

    std::string host_;
    std::size_t port_;
    std::string username_;
    std::string password_;
    std::size_t database_;
    std::size_t connect_timeout_;
    std::size_t timeout_;
    std::size_t pool_size_;
};

inline bool load_config_from_json(const json_type& jconfig,
    config& out_config, std::string& reason)
{
    if ( !jconfig.is_object() ) {
        reason = "Config must be an object";
        return false;
    }

    if ( !jconfig.contains("db") ) {
        reason = "Missing config key: 'db'";
        return false;
    }

    if ( !jconfig.at("db").is_object() ) {
        reason = "Config key 'db' must be an object";
        return false;
    }

    const json_type& db_config = jconfig.at("db");

    if ( !db_config.contains("redis") ) {
        reason = "Missing config key: 'db.redis'";
        return false;
    }

    if ( !db_config.at("redis").is_object() ) {
        reason = "Config key 'db.redis' must be an object";
        return false;
    }

    const json_type& redis_config = db_config.at("redis");

    if ( redis_config.contains("enable") ) {
        if ( !redis_config.at("enable").is_boolean() ) {
            reason = "Config key 'db.redis.enable' must be a boolean";
            return false;
        }

        out_config.enable_ = redis_config.at("enable").get<bool>();
    } else {
        out_config.enable_ = false;
    }

    if ( redis_config.contains("host") ) {
        if ( !redis_config.at("host").is_string() ) {
            reason = "Config key 'db.redis.host' must be a string";
            return false;
        }

        out_config.host_ = redis_config.at("host").get<std::string>();
    } else {
        out_config.host_ = "127.0.0.1";
    }

    if ( redis_config.contains("port") ) {
        const json_type& jport = redis_config.at("port");

        if ( !jport.is_number_unsigned() && !jport.is_number_integer() ) {
            reason = "Config key 'db.redis.port' must be a positive integer";
            return false;
        }

        long long port = jport.get<long long>();

        if ( port <= 0 || port > 65535 ) {
            reason = "Config key 'db.redis.port' must be in range 1-65535";
            return false;
        }

        out_config.port_ = static_cast<std::size_t>(port);
    } else {
        out_config.port_ = 6379;
    }

    if ( redis_config.contains("username") ) {
        if ( !redis_config.at("username").is_string() ) {
            reason = "Config key 'db.redis.username' must be a string";
            return false;
        }

        out_config.username_ =
            redis_config.at("username").get<std::string>();
    } else {
        out_config.username_ = std::string();
    }

    if ( redis_config.contains("password") ) {
        if ( !redis_config.at("password").is_string() ) {
            reason = "Config key 'db.redis.password' must be a string";
            return false;
        }

        out_config.password_ =
            redis_config.at("password").get<std::string>();
    } else {
        out_config.password_ = std::string();
    }

    if ( redis_config.contains("database") ) {
        const json_type& jdatabase = redis_config.at("database");

        if ( !jdatabase.is_number_unsigned()
            && !jdatabase.is_number_integer() ) {
            reason = "Config key 'db.redis.database' must be a non-negative integer";
            return false;
        }

        long long database = jdatabase.get<long long>();

        if ( database < 0 ) {
            reason = "Config key 'db.redis.database' must be a non-negative integer";
            return false;
        }

        out_config.database_ = static_cast<std::size_t>(database);
    } else {
        out_config.database_ = 0;
    }

    if ( redis_config.contains("connect_timeout") ) {
        const json_type& jtimeout = redis_config.at("connect_timeout");

        if ( !jtimeout.is_number_unsigned() && !jtimeout.is_number_integer() ) {
            reason = "Config key 'db.redis.connect_timeout' must be a positive integer";
            return false;
        }

        long long timeout = jtimeout.get<long long>();

        if ( timeout <= 0 ) {
            reason = "Config key 'db.redis.connect_timeout' must be a positive integer";
            return false;
        }

        out_config.connect_timeout_ = static_cast<std::size_t>(timeout);
    } else {
        out_config.connect_timeout_ = 5;
    }

    if ( redis_config.contains("timeout") ) {
        const json_type& jtimeout = redis_config.at("timeout");

        if ( !jtimeout.is_number_unsigned() && !jtimeout.is_number_integer() ) {
            reason = "Config key 'db.redis.timeout' must be a positive integer";
            return false;
        }

        long long timeout = jtimeout.get<long long>();

        if ( timeout <= 0 ) {
            reason = "Config key 'db.redis.timeout' must be a positive integer";
            return false;
        }

        out_config.timeout_ = static_cast<std::size_t>(timeout);
    } else {
        out_config.timeout_ = 5;
    }

    if ( redis_config.contains("pool_size") ) {
        const json_type& jpool_size = redis_config.at("pool_size");

        if ( !jpool_size.is_number_unsigned() && !jpool_size.is_number_integer() ) {
            reason = "Config key 'db.redis.pool_size' must be a positive integer";
            return false;
        }

        long long pool_size = jpool_size.get<long long>();

        if ( pool_size <= 0 ) {
            reason = "Config key 'db.redis.pool_size' must be a positive integer";
            return false;
        }

        out_config.pool_size_ = static_cast<std::size_t>(pool_size);
    } else {
        out_config.pool_size_ = 4;
    }

    return true;
}

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_CONFIG_HPP_
