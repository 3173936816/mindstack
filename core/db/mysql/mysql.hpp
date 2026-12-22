#ifndef _MINDSTACK_CORE_DB_MYSQL_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_HPP_

#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/value.hpp"
#include "mindstack/core/db/mysql/detail/result.hpp"
#include "mindstack/core/db/mysql/detail/statement.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"
#include "mindstack/core/db/mysql/detail/connection_pool.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace mysql
{

typedef detail::db_error db_error;
typedef detail::value value;
typedef detail::result result;
typedef detail::statement statement;
typedef detail::connection connection;
typedef detail::connection_config connection_config;
typedef detail::connection_pool connection_pool;
    
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

/*****************************************************************
 * mysql
 *****************************************************************/

#define MINDSTACK_DB_MYSQL_POOL() \
    (::mindstack::core::db::mysql::detail::fetch_connection_pool())

#endif  // _MINDSTACK_CORE_DB_MYSQL_HPP_
