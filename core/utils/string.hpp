#ifndef _MINDSTACK_CORE_UTILS_STRING_HPP_
#define _MINDSTACK_CORE_UTILS_STRING_HPP_

#include <string>

namespace mindstack
{
namespace utils
{

inline std::string trim(const std::string& value)
{
    std::size_t begin = 0;

    while ( begin < value.size()
        && ( value[begin] == ' ' || value[begin] == '\t' ) ) {
        ++begin;
    }

    std::size_t end = value.size();

    while ( end > begin
        && ( value[end - 1] == ' ' || value[end - 1] == '\t' ) ) {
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

inline bool equals_ignore_case(const std::string& left,
    const std::string& right)
{
    if ( left.size() != right.size() ) {
        return false;
    }

    for ( std::size_t i = 0; i < left.size(); ++i ) {
        char l = left[i];
        char r = right[i];

        if ( l >= 'A' && l <= 'Z' ) {
            l = static_cast<char>(l - 'A' + 'a');
        }

        if ( r >= 'A' && r <= 'Z' ) {
            r = static_cast<char>(r - 'A' + 'a');
        }

        if ( l != r ) {
            return false;
        }
    }

    return true;
}

}   // namespace utils
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTILS_STRING_HPP_
