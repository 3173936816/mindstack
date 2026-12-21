#ifndef _MINDSTACK_CORE_INIT_COMPONENTS_MIDDLEWARE_DETAIL_CORS_HPP_
#define _MINDSTACK_CORE_INIT_COMPONENTS_MIDDLEWARE_DETAIL_CORS_HPP_

#include <string>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/detail/url.hpp"
#include "mindstack/core/web/detail/context.hpp"

namespace mindstack
{
namespace core
{
namespace init
{
namespace detail
{

inline std::string cors_trim(const std::string& value)
{
    std::size_t begin = 0;
    std::size_t end = value.size();

    while ( begin < end && ( value[begin] == ' ' || value[begin] == '\t' ) ) {
        ++begin;
    }

    while ( end > begin
            && ( value[end - 1] == ' ' || value[end - 1] == '\t' ) ) {
        --end;
    }

    return value.substr(begin, end - begin);
}

inline bool cors_equals_ignore_case(const std::string& left,
    const std::string& right)
{
    return ::mindstack::core::web::detail::lowercase(left)
        == ::mindstack::core::web::detail::lowercase(right);
}

inline bool cors_string_has_wildcard(const std::string& value)
{
    std::size_t begin = 0;

    while ( begin <= value.size() ) {
        std::size_t end = value.find(',', begin);

        if ( end == std::string::npos ) {
            end = value.size();
        }

        if ( cors_trim(value.substr(begin, end - begin)) == "*" ) {
            return true;
        }

        if ( end == value.size() ) {
            break;
        }

        begin = end + 1;
    }

    return false;
}

inline bool cors_string_allows(const std::string& allowed_values,
    const std::string& value, bool ignore_case)
{
    std::size_t begin = 0;

    while ( begin <= allowed_values.size() ) {
        std::size_t end = allowed_values.find(',', begin);

        if ( end == std::string::npos ) {
            end = allowed_values.size();
        }

        std::string allowed = cors_trim(
            allowed_values.substr(begin, end - begin));

        if ( allowed == "*" ) {
            return true;
        }

        if ( ignore_case
                ? cors_equals_ignore_case(allowed, value)
                : allowed == value ) {
            return true;
        }

        if ( end == allowed_values.size() ) {
            break;
        }

        begin = end + 1;
    }

    return false;
}

inline bool cors_list_has_wildcard(const json_type& cors,
    const std::string& key)
{
    auto iter = cors.find(key);

    if ( iter == cors.end() ) {
        return true;
    }

    if ( iter->is_string() ) {
        return cors_string_has_wildcard(iter->get<std::string>());
    }

    if ( iter->is_array() ) {
        for ( auto item = iter->begin(); item != iter->end(); ++item ) {
            if ( item->is_string()
                    && cors_string_has_wildcard(item->get<std::string>()) ) {
                return true;
            }
        }
    }

    return false;
}

inline bool cors_list_allows(const json_type& cors, const std::string& key,
    const std::string& value, bool ignore_case)
{
    auto iter = cors.find(key);

    if ( iter == cors.end() ) {
        return true;
    }

    if ( iter->is_string() ) {
        return cors_string_allows(iter->get<std::string>(),
            value, ignore_case);
    }

    if ( iter->is_array() ) {
        for ( auto item = iter->begin(); item != iter->end(); ++item ) {
            if ( !item->is_string() ) {
                continue;
            }

            if ( cors_string_allows(item->get<std::string>(),
                    value, ignore_case) ) {
                return true;
            }
        }

        return false;
    }

    return true;
}

inline bool cors_headers_allowed(const json_type& cors,
    const std::string& request_headers)
{
    std::size_t begin = 0;

    while ( begin < request_headers.size() ) {
        std::size_t end = request_headers.find(',', begin);

        if ( end == std::string::npos ) {
            end = request_headers.size();
        }

        std::string name = cors_trim(
            request_headers.substr(begin, end - begin));

        if ( !name.empty()
                && !cors_list_allows(cors, "allow_headers", name, true) ) {
            return false;
        }

        begin = end + 1;
    }

    return true;
}

inline std::string cors_join_list(const json_type& cors,
    const std::string& key)
{
    auto iter = cors.find(key);

    if ( iter == cors.end() ) {
        return std::string();
    }

    if ( iter->is_string() ) {
        return iter->get<std::string>();
    }

    if ( !iter->is_array() ) {
        return std::string();
    }

    std::string result;

    for ( auto item = iter->begin(); item != iter->end(); ++item ) {
        if ( !item->is_string() ) {
            continue;
        }

        if ( !result.empty() ) {
            result += ", ";
        }

        result += item->get<std::string>();
    }

    return result;
}

inline std::string cors_get_header(
    ::mindstack::core::web::detail::context& ctx, const std::string& name)
{
    auto iter = ctx.get_request().get_field(name);

    if ( iter == ctx.get_request().field_end() ) {
        return std::string();
    }

    return iter->second;
}

}   // namespace detail
}   // namespace init
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_COMPONENTS_MIDDLEWARE_DETAIL_CORS_HPP_
