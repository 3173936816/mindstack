#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_VALUE_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_VALUE_HPP_

#include <string>
#include <utility>

#include "mindstack/core/db/mysql/detail/error.hpp"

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

class value
{
public:
    enum kind
    {
        null_kind,
        signed_kind,
        unsigned_kind,
        real_kind,
        text_kind
    };

public:
    value() :
        kind_(null_kind),
        signed_value_(0),
        unsigned_value_(0),
        real_value_(0),
        text_value_() {}

    static value make_null()
    {
        return value();
    }

    static value make_signed(long long data)
    {
        value result;
        result.kind_ = signed_kind;
        result.signed_value_ = data;
        return result;
    }

    static value make_unsigned(unsigned long long data)
    {
        value result;
        result.kind_ = unsigned_kind;
        result.unsigned_value_ = data;
        return result;
    }

    static value make_real(double data)
    {
        value result;
        result.kind_ = real_kind;
        result.real_value_ = data;
        return result;
    }

    static value make_text(std::string data)
    {
        value result;
        result.kind_ = text_kind;
        result.text_value_ = std::move(data);
        return result;
    }

    kind get_kind() const
    {
        return kind_;
    }

    bool is_null() const
    {
        return kind_ == null_kind;
    }

    bool is_signed_integer() const
    {
        return kind_ == signed_kind;
    }

    bool is_unsigned_integer() const
    {
        return kind_ == unsigned_kind;
    }

    bool is_real() const
    {
        return kind_ == real_kind;
    }

    bool is_text() const
    {
        return kind_ == text_kind;
    }

    long long as_int64() const
    {
        if ( kind_ != signed_kind ) {
            throw db_error(
                "db::value::as_int64 : value is not a signed integer");
        }

        return signed_value_;
    }

    unsigned long long as_uint64() const
    {
        if ( kind_ != unsigned_kind ) {
            throw db_error(
                "db::value::as_uint64 : value is not an unsigned integer");
        }

        return unsigned_value_;
    }

    double as_double() const
    {
        if ( kind_ != real_kind ) {
            throw db_error("db::value::as_double : value is not a real number");
        }

        return real_value_;
    }

    const std::string& as_string() const
    {
        if ( kind_ != text_kind ) {
            throw db_error("db::value::as_string : value is not text");
        }

        return text_value_;
    }

    std::string to_string() const
    {
        switch ( kind_ ) {
            case null_kind : {
                return "NULL";
            }
            case signed_kind : {
                return std::to_string(signed_value_);
            }
            case unsigned_kind : {
                return std::to_string(unsigned_value_);
            }
            case real_kind : {
                return std::to_string(real_value_);
            }
            case text_kind : {
                return text_value_;
            }
        }

        return std::string();
    }

private:
    kind kind_;
    long long signed_value_;
    unsigned long long unsigned_value_;
    double real_value_;
    std::string text_value_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_VALUE_HPP_
