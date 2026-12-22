#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_MYSQL_UTIL_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_MYSQL_UTIL_HPP_

#include <cerrno>
#include <string>
#include <cstdlib>
#include <utility>

#include <mysql.h>

#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/value.hpp"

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

inline bool is_mysql_integer_type(enum enum_field_types type)
{
    switch ( type ) {
        case MYSQL_TYPE_TINY :
        case MYSQL_TYPE_SHORT :
        case MYSQL_TYPE_LONG :
        case MYSQL_TYPE_INT24 :
        case MYSQL_TYPE_LONGLONG :
        case MYSQL_TYPE_YEAR : {
            return true;
        }
        default : {
            return false;
        }
    }
}

inline bool is_mysql_real_type(enum enum_field_types type)
{
    return type == MYSQL_TYPE_FLOAT || type == MYSQL_TYPE_DOUBLE;
}

inline value make_value_from_field(const MYSQL_FIELD& field,
    std::string data)
{
    if ( is_mysql_integer_type(field.type) ) {
        char* end = 0;
        errno = 0;

        if ( field.flags & UNSIGNED_FLAG ) {
            unsigned long long number =
                std::strtoull(data.c_str(), &end, 10);

            if ( errno == ERANGE || end == data.c_str() || *end != '\0' ) {
                throw db_error(
                    "db::value : invalid unsigned integer '" + data + "'");
            }

            return value::make_unsigned(number);
        }

        long long number = std::strtoll(data.c_str(), &end, 10);

        if ( errno == ERANGE || end == data.c_str() || *end != '\0' ) {
            throw db_error(
                "db::value : invalid signed integer '" + data + "'");
        }

        return value::make_signed(number);
    }

    if ( is_mysql_real_type(field.type) ) {
        char* end = 0;
        errno = 0;

        double number = std::strtod(data.c_str(), &end);

        if ( errno == ERANGE || end == data.c_str() || *end != '\0' ) {
            throw db_error(
                "db::value : invalid real number '" + data + "'");
        }

        return value::make_real(number);
    }

    return value::make_text(std::move(data));
}

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_MYSQL_UTIL_HPP_
