#ifndef _MINDSTACK_CORE_UTILS_PATH_HPP_
#define _MINDSTACK_CORE_UTILS_PATH_HPP_

#include <string>
#include <vector>
#include <cstddef>

namespace mindstack
{
namespace utils
{

inline std::string normalize_path(const std::string& path)
{
    if ( path.empty() ) {
        return "/";
    }

    std::string result = path;

    while ( result.size() > 1 && result[result.size() - 1] == '/' ) {
        result.erase(result.size() - 1);
    }

    return result;
}

inline bool is_safe_relative_path(const std::string& path)
{
    if ( path.empty() || path[0] == '/' ) {
        return false;
    }

    std::size_t begin = 0;

    while ( begin <= path.size() ) {
        std::size_t end = path.find('/', begin);

        if ( end == std::string::npos ) {
            end = path.size();
        }

        if ( path.substr(begin, end - begin) == ".." ) {
            return false;
        }

        begin = end + 1;
    }

    return true;
}

inline void split_path(const std::string& path,
    std::vector<std::string>& parts)
{
    parts.clear();

    std::size_t begin = 0;

    while ( begin < path.size() ) {
        if ( path[begin] == '/' ) {
            ++begin;
            continue;
        }

        std::size_t end = path.find('/', begin);

        if ( end == std::string::npos ) {
            end = path.size();
        }

        parts.push_back(path.substr(begin, end - begin));
        begin = end;
    }
}

}   // namespace utils
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTILS_PATH_HPP_
