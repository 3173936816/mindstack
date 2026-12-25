#ifndef _MINDSTACK_CORE_DB_REDIS_REDIS_HPP_
#define _MINDSTACK_CORE_DB_REDIS_REDIS_HPP_

#include "mindstack/core/db/redis/detail/error.hpp"
#include "mindstack/core/db/redis/detail/value.hpp"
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

typedef detail::db_error db_error;
typedef detail::value value;
typedef detail::connection connection;
typedef detail::connection_config connection_config;
typedef detail::connection_pool connection_pool;

}   // namespace redis
}   // namespace db
}   // namespace core
}   // namespace mindstack

/*****************************************************************
 * redis
 *****************************************************************/

#define MINDSTACK_DB_REDIS_POOL() \
    (::mindstack::core::db::redis::detail::fetch_connection_pool())

#endif  // _MINDSTACK_CORE_DB_REDIS_REDIS_HPP_
