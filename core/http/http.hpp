#ifndef _MINDSTACK_CORE_HTTP_HTTP_HPP_
#define _MINDSTACK_CORE_HTTP_HTTP_HPP_

#include <string>
#include <cstring>

#include <uriparser/Uri.h>
#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/utils/string.hpp"

namespace mindstack
{
namespace http
{

typedef lcy::bytra::http::method method_type;
typedef lcy::bytra::http::status status_type;
typedef lcy::bytra::http::version version_type;

typedef lcy::bytra::http::request<
    lcy::bytra::flat_buffer
> request_type;

typedef lcy::bytra::http::response<
    lcy::bytra::flat_buffer
> response_type;

typedef lcy::bytra::http::request_parser<
    lcy::bytra::flat_buffer
> request_parser_type;

typedef lcy::bytra::http::response_parser<
    lcy::bytra::flat_buffer
> response_parser_type;


inline std::string method_to_string(method_type method,
    std::string default_value = "")
{
    return lcy::bytra::http::method_to_string(method, default_value);
}

inline bool method_from_string(const std::string& text,
    method_type& method)
{
    return lcy::bytra::http::method_from_string(text, method);
}

inline std::string version_to_string(version_type version,
    std::string default_value = "")
{
    return lcy::bytra::http::version_to_string(version, default_value);
}

inline bool version_from_string(const std::string& text,
    version_type& version)
{
    return lcy::bytra::http::version_from_string(text, version);
}

inline std::string status_to_string(status_type status)
{
    return lcy::bytra::http::status_to_string(status);
}

inline std::string status_to_reason(status_type status,
    std::string default_value = "")
{
    return lcy::bytra::http::status_to_reason(status, default_value);
}

inline bool status_from_string(const std::string& text,
    status_type& status)
{
    return lcy::bytra::http::status_from_string(text, status);
}

// Practical methods of the response
inline void set_response_body(response_type& response,
    const std::string& content_type, const std::string& body)
{
    lcy::bytra::flat_buffer& buffer = response.body_container();

    buffer.clear();

    if ( !body.empty() ) {
        auto view = buffer.prepare(body.size());
        std::memcpy(view.data(), body.data(), body.size());
        buffer.commit(body.size());
    }

    response.remove_fields("Content-Type");
    response.set_field("Content-Type", content_type);
    response.remove_fields("Content-Length");
    response.set_field("Content-Length", std::to_string(body.size()));
}

inline void set_error_response(const request_type& request,
    response_type& response, const std::string& message)
{
    response.set_version(request.get_version());
    response.set_status(status_type::internal_server_error);
    set_response_body(response, "text/plain; charset=utf-8", message);
}


// Practical methods of the url
inline std::string url_decode(const std::string& value, bool plus_to_space = true)
{
    if ( value.empty() ) {
        return std::string();
    }

    std::string result(value);
    result.push_back('\0');

    const char* end = uriUnescapeInPlaceExA(
        &result[0], plus_to_space ? URI_TRUE : URI_FALSE, URI_BR_DONT_TOUCH);

    result.resize(static_cast<std::size_t>(end - result.data()));

    return result;
}

inline void parse_form_data(const std::string& data, json_type& out_data)
{
    out_data = json_type::object();

    std::size_t begin = 0;

    while ( begin < data.size() ) {
        std::size_t end = data.find('&', begin);

        if ( end == std::string::npos ) {
            end = data.size();
        }

        std::string item = data.substr(begin, end - begin);

        if ( !item.empty() ) {
            std::size_t equal = item.find('=');

            if ( equal == std::string::npos ) {
                out_data[url_decode(item)] = std::string();
            } else {
                out_data[url_decode(item.substr(0, equal))] =
                    url_decode(item.substr(equal + 1));
            }
        }

        begin = end + 1;
    }
}

inline bool parse_url(const std::string& target,
    std::string& out_path, json_type& out_query)
{
    out_path.clear();
    out_query = json_type::object();

    UriUriA uri = {};
    UriParserStateA state;
    state.uri = &uri;

    if ( uriParseUriA(&state, target.c_str()) != URI_SUCCESS ) {
        uriFreeUriMembersA(&uri);
        return false;
    }

    if ( uri.absolutePath == URI_TRUE
        || ( uri.hostText.first != 0
            && uri.hostText.first != uri.hostText.afterLast
            && uri.pathHead != 0 ) ) {
        out_path.push_back('/');
    }

    for ( auto segment = uri.pathHead; segment != 0; segment = segment->next ) {
        if ( !out_path.empty() && out_path[out_path.size() - 1] != '/' ) {
            out_path.push_back('/');
        }

        out_path.append(segment->text.first,
            segment->text.afterLast - segment->text.first);
    }

    if ( uri.query.first != 0 && uri.query.first != uri.query.afterLast ) {
        UriQueryListA* query_list = 0;
        int item_count = 0;

        if ( uriDissectQueryMallocA(&query_list, &item_count,
                uri.query.first, uri.query.afterLast) != URI_SUCCESS ) {
            uriFreeUriMembersA(&uri);
            return false;
        }

        for ( UriQueryListA* item = query_list;
                item != 0; item = item->next ) {
            out_query[item->key] = item->value ? item->value : "";
        }

        uriFreeQueryListA(query_list);
    }

    uriFreeUriMembersA(&uri);
    return true;
}

inline bool parse_url(const request_type& request,
    std::string& out_path, json_type& out_query)
{
    return parse_url(request.get_target(), out_path, out_query);
}


// Practical methods of the cookie
inline void parse_cookies(const std::string& header, json_type& out_cookies)
{
    out_cookies = json_type::object();

    std::size_t begin = 0;

    while ( begin < header.size() ) {
        std::size_t end = header.find(';', begin);

        if ( end == std::string::npos ) {
            end = header.size();
        }

        std::string item = utils::trim(header.substr(begin, end - begin));

        if ( !item.empty() ) {
            std::size_t equal = item.find('=');

            if ( equal == std::string::npos ) {
                out_cookies[item] = std::string();
            } else {
                std::string name = utils::trim(item.substr(0, equal));
                std::string value = utils::trim(item.substr(equal + 1));

                if ( value.size() >= 2
                    && value.front() == '"'
                    && value.back() == '"' ) {
                    value = value.substr(1, value.size() - 2);
                }

                if ( !name.empty() ) {
                    out_cookies[name] = value;
                }
            }
        }

        begin = end + 1;
    }
}

inline void parse_cookies(const request_type& request, json_type& out_cookies)
{
    out_cookies = json_type::object();

    auto iter = request.get_field("Cookie");

    if ( iter != request.field_end() ) {
        parse_cookies(iter->second, out_cookies);
    }
}

}   // namespace http
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_HTTP_HTTP_HPP_
