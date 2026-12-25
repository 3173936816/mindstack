#ifndef _MINDSTACK_CORE_UTIL_STRING_HPP_
#define _MINDSTACK_CORE_UTIL_STRING_HPP_

#include <cctype>
#include <cstddef>
#include <string>

namespace mindstack
{
namespace util
{

inline bool is_space_char(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

inline std::string trim(const std::string& value)
{
    std::size_t begin = 0;
    std::size_t end = value.size();

    while ( begin < end && is_space_char(value[begin]) ) {
        ++begin;
    }

    while ( end > begin && is_space_char(value[end - 1]) ) {
        --end;
    }

    return value.substr(begin, end - begin);
}

inline std::string lowercase(const std::string& value)
{
    std::string result;
    result.reserve(value.size());

    for ( std::size_t i = 0; i < value.size(); ++i ) {
        char c = value[i];
        result.push_back(( c >= 'A' && c <= 'Z' )
            ? static_cast<char>(c - 'A' + 'a') : c);
    }

    return result;
}

inline bool starts_with(const std::string& value, const std::string& prefix)
{
    return value.size() >= prefix.size()
        && value.compare(0, prefix.size(), prefix) == 0;
}

inline bool equals_ignore_case(const std::string& left,
    const std::string& right)
{
    if ( left.size() != right.size() ) {
        return false;
    }

    for ( std::size_t i = 0; i < left.size(); ++i ) {
        if ( std::tolower(static_cast<unsigned char>(left[i]))
                != std::tolower(static_cast<unsigned char>(right[i])) ) {
            return false;
        }
    }

    return true;
}

}   // namespace util
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTIL_STRING_HPP_
