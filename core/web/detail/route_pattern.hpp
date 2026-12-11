#ifndef __MINDSTACK_CORE_WEB_DETAIL_ROUTE_PATTERN_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_ROUTE_PATTERN_HPP__

#include <cstddef>
#include <string>
#include <vector>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/detail/url.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

inline bool is_dynamic_pattern(const std::string& path)
{
    return path.find(':') != std::string::npos
        || path.find('*') != std::string::npos;
}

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

inline std::vector<std::string> split_path(const std::string& path)
{
    std::vector<std::string> parts;
    std::string::size_type begin = 0;

    while ( begin < path.size() ) {
        if ( path[begin] == '/' ) {
            ++begin;
            continue;
        }

        std::string::size_type end = path.find('/', begin);

        if ( end == std::string::npos ) {
            end = path.size();
        }

        parts.push_back(path.substr(begin, end - begin));
        begin = end;
    }

    return parts;
}

inline bool match_pattern(const std::string& pattern,
    const std::string& path, json_type& params)
{
    const std::vector<std::string> pattern_parts = split_path(pattern);
    const std::vector<std::string> path_parts = split_path(path);

    for ( std::size_t i = 0; i < pattern_parts.size(); ++i ) {
        if ( pattern_parts[i] == "*" ) {
            std::string rest;

            for ( std::size_t j = i; j < path_parts.size(); ++j ) {
                if ( !rest.empty() ) {
                    rest.push_back('/');
                }

                rest += path_parts[j];
            }

            params["path"] = url_decode(rest, false);
            return true;
        }

        if ( i >= path_parts.size() ) {
            return false;
        }

        if ( !pattern_parts[i].empty()
            && pattern_parts[i][0] == ':' ) {
            if ( path_parts[i].empty() ) {
                return false;
            }

            params[pattern_parts[i].substr(1)] =
                url_decode(path_parts[i], false);
        } else if ( pattern_parts[i] != path_parts[i] ) {
            return false;
        }
    }

    return pattern_parts.size() == path_parts.size();
}

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_ROUTE_PATTERN_HPP__
