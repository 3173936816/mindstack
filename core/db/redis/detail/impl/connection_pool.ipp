#include <list>
#include <mutex>
#include <limits>
#include <memory>
#include <string>
#include <cstddef>
#include <utility>
#include <stdexcept>
#include <condition_variable>

#include "mindstack/core/db/redis/detail/error.hpp"
#include "mindstack/core/db/redis/detail/connection.hpp"
#include "mindstack/core/db/redis/detail/connection_pool.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace redis
{
namespace detail
{

inline std::string read_redis_config_string(const json_type& json,
    const char* key, std::string default_value, const std::string& context)
{
    auto iter = json.find(key);

    if ( iter == json.end() ) {
        return default_value;
    }

    if ( !iter->is_string() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a string");
    }

    return iter->get<std::string>();
}

inline bool read_redis_config_bool(const json_type& json,
    const char* key, bool default_value, const std::string& context)
{
    auto iter = json.find(key);

    if ( iter == json.end() ) {
        return default_value;
    }

    if ( !iter->is_boolean() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a boolean");
    }

    return iter->get<bool>();
}

inline long long read_redis_config_integer(const json_type& json,
    const char* key, long long default_value, const std::string& context)
{
    auto iter = json.find(key);

    if ( iter == json.end() ) {
        return default_value;
    }

    if ( !iter->is_number_integer() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be an integer");
    }

    return iter->get<long long>();
}

inline connection_pool::connection_pool() :
    config_(),
    mutex_(),
    started_(false),
    total_(0),
    condition_(),
    idle_() {}

inline connection_pool::~connection_pool()
{
    stop();
}

inline void connection_pool::load_config_from_json(const json_type& json)
{
    if ( !json.is_object() ) {
        throw std::runtime_error(
            "db::redis::connection_pool::load_config_from_json : "
            "json is not object");
    }

    auto db_iter = json.find("db");

    if ( db_iter == json.end() ) {
        config_ = connection_config();
        return;
    }

    if ( !db_iter->is_object() ) {
        throw std::runtime_error(
            "db::redis::connection_pool::load_config_from_json : "
            "'db' must be an object");
    }

    auto iter = db_iter->find("redis");

    if ( iter == db_iter->end() ) {
        config_ = connection_config();
        return;
    }

    if ( !iter->is_object() ) {
        throw std::runtime_error(
            "db::redis::connection_pool::load_config_from_json : "
            "'db.redis' must be an object");
    }

    std::string context =
        "db::redis::connection_pool::load_config_from_json";
    connection_config config;

    config.enable = read_redis_config_bool(*iter, "enable",
        config.enable, context);
    config.host = read_redis_config_string(*iter, "host",
        config.host, context);
    config.username = read_redis_config_string(*iter, "username",
        config.username, context);
    config.password = read_redis_config_string(*iter, "password",
        config.password, context);

    long long port = read_redis_config_integer(*iter, "port",
        config.port, context);

    if ( port <= 0 || port > 65535 ) {
        throw std::runtime_error(
            context + " : 'port' must be in range 1..65535");
    }

    config.port = static_cast<unsigned int>(port);

    long long database = read_redis_config_integer(*iter, "database",
        config.database, context);

    if ( database < 0
            || database > static_cast<long long>(
                std::numeric_limits<unsigned int>::max()) ) {
        throw std::runtime_error(
            context + " : 'database' must be a non-negative integer");
    }

    config.database = static_cast<unsigned int>(database);

    long long connect_timeout = read_redis_config_integer(*iter,
        "connect_timeout", config.connect_timeout, context);

    if ( connect_timeout <= 0
            || connect_timeout > static_cast<long long>(
                std::numeric_limits<unsigned int>::max()) ) {
        throw std::runtime_error(
            context + " : 'connect_timeout' must be positive");
    }

    config.connect_timeout = static_cast<unsigned int>(connect_timeout);

    long long timeout = read_redis_config_integer(*iter, "timeout",
        config.timeout, context);

    if ( timeout < 0
            || timeout > static_cast<long long>(
                std::numeric_limits<unsigned int>::max()) ) {
        throw std::runtime_error(
            context + " : 'timeout' must be a non-negative integer");
    }

    config.timeout = static_cast<unsigned int>(timeout);

    long long pool_size = read_redis_config_integer(*iter, "pool_size",
        static_cast<long long>(config.pool_size), context);

    if ( pool_size <= 0 ) {
        throw std::runtime_error(
            context + " : 'pool_size' must be positive");
    }

    config.pool_size = static_cast<std::size_t>(pool_size);
    config_ = config;
}

inline const connection_config& connection_pool::get_config() const
{
    return config_;
}

inline void connection_pool::start()
{
    if ( !config_.enable ) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);

        if ( started_ ) {
            return;
        }

        started_ = true;
    }

    std::list<std::shared_ptr<connection>> warmup;

    try {
        for ( std::size_t i = 0; i < config_.pool_size; ++i ) {
            warmup.push_back(acquire());
        }
    } catch ( ... ) {
        warmup.clear();
        stop();
        throw;
    }

    warmup.clear();
}

inline std::shared_ptr<connection> connection_pool::acquire()
{
    std::unique_lock<std::mutex> lock(mutex_);

    for ( ;; ) {
        if ( !config_.enable ) {
            throw db_error(
                "db::redis::connection_pool::acquire : pool is disabled");
        }

        if ( !started_ ) {
            throw db_error(
                "db::redis::connection_pool::acquire : pool is not started");
        }

        while ( !idle_.empty() ) {
            connection* conn = idle_.front();
            idle_.pop_front();

            if ( conn && conn->is_connected() ) {
                return std::shared_ptr<connection>(
                    conn, connection_deleter(this));
            }

            delete conn;

            if ( total_ > 0 ) {
                --total_;
            }
        }

        if ( total_ < config_.pool_size ) {
            ++total_;
            lock.unlock();

            connection* conn = 0;

            try {
                conn = new connection();
                conn->connect(config_);
            } catch ( ... ) {
                delete conn;

                lock.lock();

                if ( total_ > 0 ) {
                    --total_;
                }

                condition_.notify_one();
                throw;
            }

            return std::shared_ptr<connection>(
                conn, connection_deleter(this));
        }

        condition_.wait(lock);
    }
}

inline void connection_pool::stop()
{
    std::list<connection*> idle_to_close;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        started_ = false;
        idle_to_close.swap(idle_);

        if ( total_ >= idle_to_close.size() ) {
            total_ -= idle_to_close.size();
        } else {
            total_ = 0;
        }
    }

    condition_.notify_all();

    for ( auto iter = idle_to_close.begin(); iter != idle_to_close.end(); ++iter ) {
        delete *iter;
    }
}

inline bool connection_pool::release(connection* conn)
{
    bool should_delete = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        if ( !started_ || conn == 0 || !conn->is_connected()
                || idle_.size() >= config_.pool_size ) {
            if ( conn != 0 && total_ > 0 ) {
                --total_;
            }

            should_delete = true;
        } else {
            idle_.push_back(conn);
        }
    }

    condition_.notify_one();

    return !should_delete;
}

inline void connection_deleter::operator()(connection* conn) const
{
    if ( conn == 0 ) {
        return;
    }

    if ( pool == 0 || !pool->release(conn) ) {
        delete conn;
    }
}

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace core
}   // namespace mindstack
