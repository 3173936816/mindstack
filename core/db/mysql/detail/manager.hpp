#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_MANAGER_HPP_

#include <memory>
#include <string>
#include <utility>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/mysql/detail/config.hpp"
#include "mindstack/core/db/mysql/detail/stmt.hpp"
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
            throw std::runtime_error("mysql is disabled");
        }

        if ( !pool_ ) {
            throw std::runtime_error(
                "mysql connection pool is not started");
        }

        return pool_->acquire();
    }

    std::shared_ptr<stmt> prepare(const std::string& sql) const
    {
        connection_ptr conn = acquire();
        return conn->prepare(sql);
    }

private:
    config config_;
    std::shared_ptr<connection_pool> pool_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_MANAGER_HPP_
