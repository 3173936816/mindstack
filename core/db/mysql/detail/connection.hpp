#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_

#include <memory>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
{
namespace detail
{

class connection :
    private noncopyable
{
public:
    connection(std::string )
    {
        dirver_.reset(sql::mysql::get_driver_instance());
    }

private:
    std::unique_ptr<sql::Driver> driver_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_
