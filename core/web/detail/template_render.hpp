#ifndef __MINDSTACK_CORE_WEB_DETAIL_TEMPLATE_RENDER_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_TEMPLATE_RENDER_HPP__

#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

#include <mustache.hpp>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

inline kainjow::mustache::data to_mustache_data(const json_type& json)
{
    if ( json.is_object() ) {
        kainjow::mustache::object object;

        for ( auto iter = json.begin(); iter != json.end(); ++iter ) {
            object[iter.key()] = to_mustache_data(iter.value());
        }

        return kainjow::mustache::data(std::move(object));
    }

    if ( json.is_array() ) {
        kainjow::mustache::list list;

        for ( auto iter = json.begin(); iter != json.end(); ++iter ) {
            list.push_back(to_mustache_data(*iter));
        }

        return kainjow::mustache::data(std::move(list));
    }

    if ( json.is_string() ) {
        return kainjow::mustache::data(json.get<std::string>());
    }

    if ( json.is_boolean() ) {
        return kainjow::mustache::data(json.get<bool>());
    }

    if ( json.is_number_integer() ) {
        return kainjow::mustache::data(
            std::to_string(json.get<std::int64_t>()));
    }

    if ( json.is_number_unsigned() ) {
        return kainjow::mustache::data(
            std::to_string(json.get<std::uint64_t>()));
    }

    if ( json.is_number_float() ) {
        return kainjow::mustache::data(json.dump());
    }

    return kainjow::mustache::data(std::string());
}

inline std::string render_template(const std::string& file,
    const json_type& json)
{
    kainjow::mustache::data data = to_mustache_data(json);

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
