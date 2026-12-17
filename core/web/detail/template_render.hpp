#ifndef __MINDSTACK_CORE_WEB_DETAIL_TEMPLATE_RENDER_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_TEMPLATE_RENDER_HPP__

#include <string>
#include <cstdint>
#include <fstream>
#include <utility>
#include <iterator>
#include <stdexcept>

#include <mustache/mustache.hpp>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace core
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

        out = kainjow::mustache::data(std::move(object));
        return;
    }

    if ( json.is_array() ) {
        kainjow::mustache::list list;

        for ( auto iter = json.begin(); iter != json.end(); ++iter ) {
            kainjow::mustache::data value;
            to_mustache_data(*iter, value);
            list.push_back(std::move(value));
        }

        out = kainjow::mustache::data(std::move(list));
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

inline std::string render_template(const std::string& file,
    const json_type& json)
{
    kainjow::mustache::data data;
    to_mustache_data(json, data);

    std::ifstream stream(file.c_str(), std::ios::binary);

    if ( !stream ) {
        throw std::runtime_error(
            "web::detail::render_template : cannot open " + file);
    }

    std::string source(
        ( std::istreambuf_iterator<char>(stream) ),
        std::istreambuf_iterator<char>());

    kainjow::mustache::mustache tmpl(source);
    return tmpl.render(data);
}

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_TEMPLATE_RENDER_HPP__
