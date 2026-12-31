#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_MANAGER_HPP_

#include <memory>
#include <string>
#include <utility>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/redis/detail/config.hpp"
#include "mindstack/core/db/redis/detail/reply.hpp"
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

class manager :
    private noncopyable
{
private:
    manager() :
        config_(), pool_() {}

public:
    typedef connection_pool::connection_ptr connection_ptr;

    static manager& instance()
    {
        static manager m;
        return m;
    }

    const config& get_config() const
    {
        return config_;
    }

    void load_from_json(const json_type& jconfig)
    {
        std::string reason;

        if ( !load_config_from_json(jconfig, config_, reason) ) {
            throw std::runtime_error(reason);
        }

        pool_.reset();
    }

    void start()
    {
        if ( !config_.enable_ ) {
            return;
        }

        std::shared_ptr<connection_pool> pool =
            std::make_shared<connection_pool>(config_);

        pool->start();
        pool_ = pool;
    }

    void stop()
    {
        if ( pool_ ) {
            pool_->stop();
            pool_.reset();
        }
    }

    connection_ptr acquire() const
    {
        if ( !config_.enable_ ) {
            throw std::runtime_error("redis is disabled");
        }

        if ( !pool_ ) {
            throw std::runtime_error(
                "redis connection pool is not started");
        }

        return pool_->acquire();
    }

private:
    config config_;
    std::shared_ptr<connection_pool> pool_;
};

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_MANAGER_HPP_
