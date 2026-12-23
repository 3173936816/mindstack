#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_VALUE_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_VALUE_HPP_

#include <list>
#include <string>
#include <utility>
#include <cstddef>

#include "mindstack/core/db/redis/detail/error.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace redis
{
namespace detail
{

class value
{
public:
    enum kind
    {
        null_kind,
        string_kind,
        status_kind,
        integer_kind,
        real_kind,
        boolean_kind,
        array_kind
    };

    typedef std::list<value> elements_type;

public:
    value() :
        kind_(null_kind),
        integer_value_(0),
        real_value_(0),
        boolean_value_(false),
        text_value_(),
        elements_() {}

    void set_null()
    {
        reset();
    }

    void set_string(std::string data)
    {
        reset();
        kind_ = string_kind;
        text_value_ = std::move(data);
    }

    void set_status(std::string data)
    {
        reset();
        kind_ = status_kind;
        text_value_ = std::move(data);
    }

    void set_integer(long long data)
    {
        reset();
        kind_ = integer_kind;
        integer_value_ = data;
    }

    void set_real(double data)
    {
        reset();
        kind_ = real_kind;
        real_value_ = data;
    }

    void set_boolean(bool data)
    {
        reset();
        kind_ = boolean_kind;
        boolean_value_ = data;
    }

    void set_array(elements_type elements)
    {
        reset();
        kind_ = array_kind;
        elements_ = std::move(elements);
    }

    kind get_kind() const
    {
        return kind_;
    }

    bool is_null() const
    {
        return kind_ == null_kind;
    }

    bool is_string() const
    {
        return kind_ == string_kind;
    }

    bool is_status() const
    {
        return kind_ == status_kind;
    }

    bool is_integer() const
    {
        return kind_ == integer_kind;
    }

    bool is_real() const
    {
        return kind_ == real_kind;
    }

    bool is_boolean() const
    {
        return kind_ == boolean_kind;
    }

    bool is_array() const
    {
        return kind_ == array_kind;
    }

    long long as_int64() const
    {
        if ( kind_ != integer_kind ) {
            throw db_error(
                "db::redis::value::as_int64 : value is not an integer");
        }

        return integer_value_;
    }

    double as_double() const
    {
        if ( kind_ != real_kind ) {
            throw db_error(
                "db::redis::value::as_double : value is not a real number");
        }

        return real_value_;
    }

    bool as_bool() const
    {
        if ( kind_ != boolean_kind ) {
            throw db_error(
                "db::redis::value::as_bool : value is not a boolean");
        }

        return boolean_value_;
    }

    const std::string& as_string() const
    {
        if ( kind_ != string_kind && kind_ != status_kind ) {
            throw db_error("db::redis::value::as_string : value is not text");
        }

        return text_value_;
    }

    std::size_t get_element_count() const
    {
        return elements_.size();
    }

    const elements_type& get_elements() const
    {
        return elements_;
    }

    const value& get_element(std::size_t index) const
    {
        if ( index >= elements_.size() ) {
            throw db_error(
                "db::redis::value::get_element : element index out of range");
        }

        std::size_t current = 0;

        for ( auto iter = elements_.begin(); iter != elements_.end(); ++iter, ++current ) {
            if ( current == index ) {
                return *iter;
            }
        }

        throw db_error(
            "db::redis::value::get_element : element index out of range");
    }

    std::string to_string() const
    {
        switch ( kind_ ) {
            case null_kind : {
                return "NULL";
            }
            case string_kind :
            case status_kind : {
                return text_value_;
            }
            case integer_kind : {
                return std::to_string(integer_value_);
            }
            case real_kind : {
                return std::to_string(real_value_);
            }
            case boolean_kind : {
                return boolean_value_ ? "true" : "false";
            }
            case array_kind : {
                std::string result = "[";

                for ( auto iter = elements_.begin(); iter != elements_.end(); ++iter ) {
                    if ( iter != elements_.begin() ) {
                        result += ",";
                    }

                    result += iter->to_string();
                }

                result += "]";
                return result;
            }
        }

        return std::string();
    }

private:
    void reset()
    {
        kind_ = null_kind;
        integer_value_ = 0;
        real_value_ = 0;
        boolean_value_ = false;
        text_value_.clear();
        elements_.clear();
    }

private:
    kind kind_;
    long long integer_value_;
    double real_value_;
    bool boolean_value_;
    std::string text_value_;
    elements_type elements_;
};

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_VALUE_HPP_
