#ifndef _MINDSTACK_CORE_DB_REDIS_REDIS_HPP_
#define _MINDSTACK_CORE_DB_REDIS_REDIS_HPP_

#include <memory>

#include "mindstack/core/db/redis/detail/reply.hpp"
#include "mindstack/core/db/redis/detail/connection.hpp"
#include "mindstack/core/db/redis/detail/manager.hpp"
#include "mindstack/core/db/redis/detail/connection_pool.hpp"

namespace mindstack
{
namespace db
{
namespace redis
{

typedef detail::reply reply;
typedef detail::connection connection;
typedef detail::connection_pool::connection_ptr connection_ptr;

}   // namespace redis
}   // namespace db
}   // namespace mindstack

#define MINDSTACK_REDIS_ACQUIRE() \
    (::mindstack::db::redis::detail::manager::instance().acquire())

#endif  // _MINDSTACK_CORE_DB_REDIS_REDIS_HPP_
