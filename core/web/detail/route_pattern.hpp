#ifndef __MINDSTACK_CORE_WEB_DETAIL_ROUTE_PATTERN_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_ROUTE_PATTERN_HPP__

#include <cstddef>
#include <list>
#include <string>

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

inline void split_path(const std::string& path,
    std::list<std::string>& parts)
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

inline bool match_pattern(const std::string& pattern,
    const std::string& path, json_type& params)
{
    std::list<std::string> pattern_parts;
    split_path(pattern, pattern_parts);

    std::list<std::string> path_parts;
    split_path(path, path_parts);

    auto pattern_iter = pattern_parts.begin();
    auto path_iter = path_parts.begin();

    while ( pattern_iter != pattern_parts.end() ) {
        if ( *pattern_iter == "*" ) {
            std::string rest;

            while ( path_iter != path_parts.end() ) {
                if ( !rest.empty() ) {
                    rest.push_back('/');
                }

                rest += *path_iter;
                ++path_iter;
            }

            params["path"] = url_decode(rest, false);
            return true;
        }

        if ( path_iter == path_parts.end() ) {
            return false;
        }

        if ( !pattern_iter->empty() && (*pattern_iter)[0] == ':' ) {
            if ( path_iter->empty() ) {
                return false;
            }

            params[pattern_iter->substr(1)] =
                url_decode(*path_iter, false);
        } else if ( *pattern_iter != *path_iter ) {
            return false;
        }

        ++pattern_iter;
        ++path_iter;
    }

    return path_iter == path_parts.end();
}

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_ROUTE_PATTERN_HPP__
