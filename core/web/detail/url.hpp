#ifndef __MINDSTACK_CORE_WEB_DETAIL_URL_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_URL_HPP__

#include <string>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

inline bool is_hex_digit(char c)
{
    return ( c >= '0' && c <= '9' )
        || ( c >= 'a' && c <= 'f' )
        || ( c >= 'A' && c <= 'F' );
}

inline int hex_digit_value(char c)
{
    if ( c >= '0' && c <= '9' ) {
        return c - '0';
    }

    if ( c >= 'a' && c <= 'f' ) {
        return c - 'a' + 10;
    }

    return c - 'A' + 10;
}

inline std::string url_decode(const std::string& value,
    bool plus_as_space = true)
{
    std::string result;
    result.reserve(value.size());

    for ( std::size_t i = 0; i < value.size(); ++i ) {
        char c = value[i];

        if ( plus_as_space && c == '+' ) {
            result.push_back(' ');
        } else if ( c == '%' && i + 2 < value.size()
            && is_hex_digit(value[i + 1])
            && is_hex_digit(value[i + 2]) ) {
            result.push_back(static_cast<char>(
                hex_digit_value(value[i + 1]) * 16
                    + hex_digit_value(value[i + 2])));
            i += 2;
        } else {
            result.push_back(c);
        }
    }

    return result;
}

inline std::string parse_path(const std::string& target)
{
    std::string::size_type end = target.find_first_of("?#");

    if ( end == std::string::npos ) {
        return target;
    }

    return target.substr(0, end);
}

inline json_type parse_query(const std::string& target)
{
    json_type result = json_type::object();

    std::string::size_type begin = target.find('?');

    if ( begin == std::string::npos ) {
        return result;
    }

    ++begin;

    std::string::size_type end = target.find('#', begin);

    if ( end == std::string::npos ) {
        end = target.size();
    }

    while ( begin < end ) {
        std::string::size_type amp = target.find('&', begin);

        if ( amp == std::string::npos || amp > end ) {
            amp = end;
        }

        std::string item = target.substr(begin, amp - begin);

        if ( !item.empty() ) {
            std::string::size_type equal = item.find('=');

            if ( equal == std::string::npos ) {
                result[url_decode(item, true)] = std::string();
            } else {
                result[url_decode(item.substr(0, equal), true)] =
                    url_decode(item.substr(equal + 1), true);
            }
        }

        begin = amp + 1;
    }

    return result;
}

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_URL_HPP__
