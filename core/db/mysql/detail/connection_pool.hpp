#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_POOL_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_POOL_HPP_

#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <stdexcept>
#include <condition_variable>
#include <cstddef>

#include <mysql_driver.h>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/mysql/detail/config.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
{
namespace detail
{

class connection_pool :
    private noncopyable
{
private:
    struct state
    {
        std::mutex mutex;
        std::condition_variable cv;
        std::list<connection*> idle;
        std::size_t total;
        bool started;
        bool stopping;
        config cfg;

        explicit state(const config& in_cfg) :
            mutex(), cv(), idle(), total(0),
            started(false), stopping(false), cfg(in_cfg) {}
    };

public:
    typedef std::shared_ptr<connection> connection_ptr;

    explicit connection_pool(const config& cfg) :
        state_(std::make_shared<state>(cfg)) {}

    ~connection_pool()
    {
        stop();
    }

    void start()
    {
        sql::mysql::MySQL_Driver* driver =
            sql::mysql::get_driver_instance();

        if ( driver == 0 ) {
            throw std::runtime_error(
                "mysql connection pool : driver instance is null");
        }

        {
            std::lock_guard<std::mutex> lock(state_->mutex);

            if ( state_->started ) {
                return;
            }

            if ( state_->stopping ) {
                throw std::runtime_error(
                    "mysql connection pool is stopped");
            }
        }

        std::list<connection*> created;

        try {
            for ( std::size_t i = 0; i < state_->cfg.pool_size_; ++i ) {
                created.push_back(new connection(state_->cfg));
            }
        } catch ( ... ) {
            for ( auto iter = created.begin();
                    iter != created.end(); ++iter ) {
                delete *iter;
            }
            throw;
        }

        bool cancelled = false;

        {
            std::lock_guard<std::mutex> lock(state_->mutex);

            if ( state_->stopping ) {
                cancelled = true;
            } else {
                state_->idle.swap(created);
                state_->total = state_->idle.size();
                state_->started = true;
            }
        }

        if ( cancelled ) {
            for ( auto iter = created.begin();
                    iter != created.end(); ++iter ) {
                delete *iter;
            }

            throw std::runtime_error(
                "mysql connection pool is stopped");
        }

        state_->cv.notify_all();
    }

    void stop()
    {
        std::list<connection*> idle;

        {
            std::lock_guard<std::mutex> lock(state_->mutex);

            if ( state_->stopping ) {
                return;
            }

            state_->stopping = true;
            state_->started = false;
            idle.swap(state_->idle);
            state_->total -= idle.size();
        }

        for ( auto iter = idle.begin(); iter != idle.end(); ++iter ) {
            delete *iter;
        }

        state_->cv.notify_all();
    }

    connection_ptr acquire()
    {
        std::shared_ptr<state> st = state_;
        std::unique_lock<std::mutex> lock(st->mutex);

        for ( ;; ) {
            if ( !st->started || st->stopping ) {
                throw std::runtime_error(
                    "mysql connection pool is not started");
            }

            if ( !st->idle.empty() ) {
                connection* raw = st->idle.front();
                st->idle.pop_front();
                lock.unlock();

                if ( raw->is_valid() ) {
                    return make_ptr(st, raw);
                }

                delete raw;
                lock.lock();
                --st->total;
                st->cv.notify_one();
                continue;
            }

            if ( st->total < st->cfg.pool_size_ ) {
                ++st->total;
                lock.unlock();

                connection* raw = 0;

                try {
                    raw = new connection(st->cfg);
                } catch ( ... ) {
                    lock.lock();
                    --st->total;
                    st->cv.notify_one();
                    throw;
                }

                lock.lock();

                if ( !st->started || st->stopping ) {
                    lock.unlock();
                    delete raw;
                    lock.lock();
                    --st->total;
                    st->cv.notify_all();
                    throw std::runtime_error(
                        "mysql connection pool is not started");
                }

                return make_ptr(st, raw);
            }

            st->cv.wait(lock);
        }
    }

private:
    static connection_ptr make_ptr(const std::shared_ptr<state>& st,
        connection* raw)
    {
        return connection_ptr(raw, [st](connection* c) {
            release(st, c);
        });
    }

    static void release(const std::shared_ptr<state>& st,
        connection* raw)
    {
        if ( raw == 0 ) {
            return;
        }

        bool returned = false;

        if ( raw->reset() ) {
            std::lock_guard<std::mutex> lock(st->mutex);

            if ( st->started && !st->stopping ) {
                st->idle.push_front(raw);
                returned = true;
                st->cv.notify_one();
            }
        }

        if ( returned ) {
            return;
        }

        delete raw;

        std::lock_guard<std::mutex> lock(st->mutex);
        --st->total;
        st->cv.notify_all();
    }

private:
    std::shared_ptr<state> state_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_POOL_HPP_
