#ifndef _MINDSTACK_CORE_DB_MYSQL_MYSQL_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_MYSQL_HPP_

#include <memory>

#include "mindstack/core/db/mysql/detail/stmt.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"
#include "mindstack/core/db/mysql/detail/manager.hpp"
#include "mindstack/core/db/mysql/detail/connection_pool.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
{

typedef detail::connection connection;
typedef detail::stmt stmt;
typedef detail::connection_pool::connection_ptr connection_ptr;

}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#define MINDSTACK_MYSQL_ACQUIRE() \
    (::mindstack::db::mysql::detail::manager::instance().acquire())

#endif  // _MINDSTACK_CORE_DB_MYSQL_MYSQL_HPP_
