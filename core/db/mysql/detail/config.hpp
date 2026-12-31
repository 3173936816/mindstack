#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONFIG_HPP_

#include <string>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
{
namespace detail
{

struct config
{
    bool enable_;

    std::string host_;
    std::size_t port_;
    std::string user_;
    std::string password_;
    std::string database_;
    std::string charset_;
    std::size_t connect_timeout_;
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

    if ( !db_config.contains("mysql") ) {
        reason = "Missing config key: 'db.mysql'";
        return false;
    }

    if ( !db_config.at("mysql").is_object() ) {
        reason = "Config key 'db.mysql' must be an object";
        return false;
    }

    const json_type& mysql_config = db_config.at("mysql");

    if ( mysql_config.contains("enable") ) {
        if ( !mysql_config.at("enable").is_boolean() ) {
            reason = "Config key 'db.mysql.enable' must be a boolean";
            return false;
        }

        out_config.enable_ = mysql_config.at("enable").get<bool>();
    } else {
        out_config.enable_ = false;
    }

    if ( mysql_config.contains("host") ) {
        if ( !mysql_config.at("host").is_string() ) {
            reason = "Config key 'db.mysql.host' must be a string";
            return false;
        }

        out_config.host_ = mysql_config.at("host").get<std::string>();
    } else {
        out_config.host_ = "127.0.0.1";
    }

    if ( mysql_config.contains("port") ) {
        const json_type& jport = mysql_config.at("port");

        if ( !jport.is_number_unsigned() && !jport.is_number_integer() ) {
            reason = "Config key 'db.mysql.port' must be a positive integer";
            return false;
        }

        long long port = jport.get<long long>();

        if ( port <= 0 || port > 65535 ) {
            reason = "Config key 'db.mysql.port' must be in range 1-65535";
            return false;
        }

        out_config.port_ = static_cast<std::size_t>(port);
    } else {
        out_config.port_ = 3306;
    }

    if ( mysql_config.contains("user") ) {
        if ( !mysql_config.at("user").is_string() ) {
            reason = "Config key 'db.mysql.user' must be a string";
            return false;
        }

        out_config.user_ = mysql_config.at("user").get<std::string>();
    } else {
        out_config.user_ = "root";
    }

    if ( mysql_config.contains("password") ) {
        if ( !mysql_config.at("password").is_string() ) {
            reason = "Config key 'db.mysql.password' must be a string";
            return false;
        }

        out_config.password_ = mysql_config.at("password").get<std::string>();
    } else {
        out_config.password_ = std::string();
    }

    if ( mysql_config.contains("database") ) {
        if ( !mysql_config.at("database").is_string() ) {
            reason = "Config key 'db.mysql.database' must be a string";
            return false;
        }

        out_config.database_ = mysql_config.at("database").get<std::string>();
    } else {
        out_config.database_ = "mindstack";
    }

    if ( mysql_config.contains("charset") ) {
        if ( !mysql_config.at("charset").is_string() ) {
            reason = "Config key 'db.mysql.charset' must be a string";
            return false;
        }

        out_config.charset_ = mysql_config.at("charset").get<std::string>();
    } else {
        out_config.charset_ = "utf8mb4";
    }

    if ( mysql_config.contains("connect_timeout") ) {
        const json_type& jtimeout = mysql_config.at("connect_timeout");

        if ( !jtimeout.is_number_unsigned() && !jtimeout.is_number_integer() ) {
            reason = "Config key 'db.mysql.connect_timeout' must be a positive integer";
            return false;
        }

        long long timeout = jtimeout.get<long long>();

        if ( timeout <= 0 ) {
            reason = "Config key 'db.mysql.connect_timeout' must be a positive integer";
            return false;
        }

        out_config.connect_timeout_ = static_cast<std::size_t>(timeout);
    } else {
        out_config.connect_timeout_ = 5;
    }

    if ( mysql_config.contains("pool_size") ) {
        const json_type& jpool_size = mysql_config.at("pool_size");

        if ( !jpool_size.is_number_unsigned() && !jpool_size.is_number_integer() ) {
            reason = "Config key 'db.mysql.pool_size' must be a positive integer";
            return false;
        }

        long long pool_size = jpool_size.get<long long>();

        if ( pool_size <= 0 ) {
            reason = "Config key 'db.mysql.pool_size' must be a positive integer";
            return false;
        }

        out_config.pool_size_ = static_cast<std::size_t>(pool_size);
    } else {
        out_config.pool_size_ = 4;
    }

    return true;
}

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONFIG_HPP_
