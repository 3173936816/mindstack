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

}   // namespace utils
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTILS_STRING_HPP_
