#ifndef _MINDSTACK_CORE_WEB_DETAIL_RENDER_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_RENDER_HPP_

#include <string>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <utility>
#include <iterator>
#include <stdexcept>

#include <mustache.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/http/http.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

inline void to_mustache_data(const json_type& json,
    kainjow::mustache::data& out)
{
    if ( json.is_object() ) {
        kainjow::mustache::object object;

        for ( auto iter = json.begin(); iter != json.end(); ++iter ) {
            kainjow::mustache::data value;
            to_mustache_data(iter.value(), value);
            object[iter.key()] = std::move(value);
        }

        out = kainjow::mustache::data(object);
        return;
    }

    if ( json.is_array() ) {
        kainjow::mustache::list list;

        for ( auto iter = json.begin(); iter != json.end(); ++iter ) {
            kainjow::mustache::data value;
            to_mustache_data(*iter, value);
            list.push_back(std::move(value));
        }

        out = kainjow::mustache::data(list);
        return;
    }

    if ( json.is_string() ) {
        out = kainjow::mustache::data(json.get<std::string>());
        return;
    }

    if ( json.is_boolean() ) {
        out = kainjow::mustache::data(json.get<bool>());
        return;
    }

    if ( json.is_number_integer() ) {
        out = kainjow::mustache::data(
            std::to_string(json.get<std::int64_t>()));
        return;
    }

    if ( json.is_number_unsigned() ) {
        out = kainjow::mustache::data(
            std::to_string(json.get<std::uint64_t>()));
        return;
    }

    if ( json.is_number_float() ) {
        out = kainjow::mustache::data(json.dump());
        return;
    }

    out = kainjow::mustache::data(std::string());
}

inline bool render(const http::request_type& request,
    http::response_type& response, const std::string& file,
    const json_type& json = json_type::object())
{
    try {
        kainjow::mustache::data data;
        to_mustache_data(json, data);

        std::ifstream stream(file.c_str(), std::ios::binary);

        if ( !stream ) {
            http::set_error_response(request, response,
                "web::detail::render : cannot open " + file);
            return false;
        }

        std::string source(
            ( std::istreambuf_iterator<char>(stream) ),
            std::istreambuf_iterator<char>());

        kainjow::mustache::mustache tmpl(source);

        if ( !tmpl.is_valid() ) {
            http::set_error_response(request, response,
                "web::detail::render : invalid template " + file
                + " : " + tmpl.error_message());
            return false;
        }

        std::string body = tmpl.render(data);

        response.set_version(request.get_version());
        response.set_status(http::status_type::ok);
        http::set_response_body(response, "text/html; charset=utf-8", body);
        return true;
    } catch ( const std::exception& e ) {
        http::set_error_response(request, response,
            std::string("web::detail::render : ") + e.what());
        return false;
    } catch ( ... ) {
        http::set_error_response(request, response,
            "web::detail::render : unknown error");
        return false;
    }
}

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_RENDER_HPP_
