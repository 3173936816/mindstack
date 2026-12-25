#include <list>
#include <mutex>
#include <string>
#include <limits>
#include <memory>
#include <utility>
#include <cstddef>
#include <stdexcept>
#include <condition_variable>

#include "mindstack/core/util/json.hpp"
#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"
#include "mindstack/core/db/mysql/detail/connection_pool.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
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
    std::string context =
        "db::connection_pool::load_config_from_json";

    util::require_object(json, context);

    const json_type* db = util::find_object(json, "db", context);

    if ( !db ) {
        config_ = connection_config();
        return;
    }

    const json_type* mysql = util::find_object(*db, "mysql", context);

    if ( !mysql ) {
        config_ = connection_config();
        return;
    }

    connection_config config;

    config.enable = util::get_bool(*mysql, "enable",
        config.enable, context);
    config.host = util::get_string(*mysql, "host",
        config.host, context);
    config.user = util::get_string(*mysql, "user",
        config.user, context);
    config.password = util::get_string(*mysql, "password",
        config.password, context);
    config.database = util::get_string(*mysql, "database",
        config.database, context);
    config.charset = util::get_string(*mysql, "charset",
        config.charset, context);
    config.unix_socket = util::get_string(*mysql, "unix_socket",
        config.unix_socket, context);

    long long port = util::get_integer_in_range(*mysql, "port",
        config.port, 1, 65535, context);
    config.port = static_cast<unsigned int>(port);

    long long connect_timeout = util::get_integer_in_range(*mysql,
        "connect_timeout", config.connect_timeout, 1,
        static_cast<long long>(std::numeric_limits<unsigned int>::max()),
        context);
    config.connect_timeout = static_cast<unsigned int>(connect_timeout);

    long long pool_size = util::get_integer_in_range(*mysql,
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
    if ( !config_.enable || started_ ) {
        return;
    }

    std::list<connection*> warmup;
    connection* conn = 0;

    try {
        for ( std::size_t i = 0; i < config_.pool_size; ++i ) {
            conn = new connection();
            conn->connect(config_);
            warmup.push_back(conn);
            conn = 0;
        }
    } catch ( ... ) {
        delete conn;

        for ( auto iter = warmup.begin(); iter != warmup.end(); ++iter ) {
            delete *iter;
        }

        throw;
    }

    total_ += warmup.size();
    idle_.splice(idle_.end(), warmup);
    started_ = true;
}

inline connection::sptr_type connection_pool::acquire()
{
    std::unique_lock<std::mutex> lock(mutex_);

    for ( ;; ) {
        if ( !config_.enable ) {
            throw db_error(
                "db::connection_pool::acquire : pool is disabled");
        }

        if ( !started_ ) {
            throw db_error(
                "db::connection_pool::acquire : pool is not started");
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
    started_ = false;

    std::list<connection*> idle_to_close;
    idle_to_close.swap(idle_);

    if ( total_ >= idle_to_close.size() ) {
        total_ -= idle_to_close.size();
    } else {
        total_ = 0;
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
}   // namespace mysql
}   // namespace db
}   // namespace mindstack
