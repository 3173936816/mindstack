#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_POOL_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_POOL_HPP_

#include <list>
#include <mutex>
#include <memory>
#include <string>
#include <utility>
#include <cstddef>
#include <condition_variable>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace mysql
{
namespace detail
{

class connection_pool;

struct connection_deleter
{
    connection_pool* pool;

    explicit connection_deleter(connection_pool* pool = 0) :
        pool(pool) {}

    void operator()(connection* conn) const;
};

class connection_pool :
    private noncopyable
{
public:
    connection_pool();
    ~connection_pool();

    void load_config_from_json(const json_type& json);
    const connection_config& get_config() const;

    void start();
    void stop();
    std::shared_ptr<connection> acquire();

private:
    friend struct connection_deleter;
    bool release(connection* conn);

private:
    connection_config config_;

    std::mutex mutex_;
    bool started_;
    std::size_t total_;
    std::condition_variable condition_;
    std::list<connection*> idle_;
};

inline connection_pool& fetch_connection_pool()
{
    static connection_pool pool;
    return pool;
}

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/db/mysql/detail/impl/connection_pool.ipp"

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_POOL_HPP_
