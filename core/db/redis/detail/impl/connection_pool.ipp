#include <list>
#include <mutex>
#include <limits>
#include <memory>
#include <string>
#include <cstddef>
#include <utility>
#include <stdexcept>
#include <condition_variable>

#include "mindstack/core/util/json.hpp"
#include "mindstack/core/db/redis/detail/error.hpp"
#include "mindstack/core/db/redis/detail/connection.hpp"
#include "mindstack/core/db/redis/detail/connection_pool.hpp"

namespace mindstack
{
namespace db
{
namespace redis
{
namespace detail
{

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
    const std::string context =
        "db::redis::connection_pool::load_config_from_json";

    util::require_object(json, context);

    const json_type* db = util::find_object(json, "db", context);

    if ( !db ) {
        config_ = connection_config();
        return;
    }

    const json_type* redis = util::find_object(*db, "redis", context);

    if ( !redis ) {
        config_ = connection_config();
        return;
    }

    connection_config config;
    const long long uint_max = static_cast<long long>(
        std::numeric_limits<unsigned int>::max());

    config.enable = util::get_bool(*redis, "enable",
        config.enable, context);
    config.host = util::get_string(*redis, "host",
        config.host, context);
    config.username = util::get_string(*redis, "username",
        config.username, context);
    config.password = util::get_string(*redis, "password",
        config.password, context);

    const long long port = util::get_integer_in_range(*redis, "port",
        config.port, 1, 65535, context);
    config.port = static_cast<unsigned int>(port);

    const long long database = util::get_integer_in_range(*redis, "database",
        config.database, 0, uint_max, context);
    config.database = static_cast<unsigned int>(database);

    const long long connect_timeout = util::get_integer_in_range(*redis,
        "connect_timeout", config.connect_timeout, 1, uint_max, context);
    config.connect_timeout = static_cast<unsigned int>(connect_timeout);

    const long long timeout = util::get_integer_in_range(*redis, "timeout",
        config.timeout, 0, uint_max, context);
    config.timeout = static_cast<unsigned int>(timeout);

    const long long pool_size = util::get_integer_in_range(*redis,
        "pool_size", static_cast<long long>(config.pool_size), 1,
        std::numeric_limits<long long>::max(), context);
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
}   // namespace mindstack
