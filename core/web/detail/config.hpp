#ifndef _MINDSTACK_CORE_WEB_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_CONFIG_HPP_

#include <string>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

struct config
{
    std::string static_path_;
    std::string not_found_page_;
    json_type cors_;
};

inline bool load_config_from_json(const json_type& jconfig,
    config& out_config, std::string& reason)
{
    if ( !jconfig.is_object() ) {
        reason = "Config must be an object";
        return false;
    }

    if ( !jconfig.contains("web") ) {
        reason = "Missing config key: 'web'";
        return false;
    }

    if ( !jconfig.at("web").is_object() ) {
        reason = "Config key 'web' must be an object";
        return false;
    }

    const json_type& web_config = jconfig.at("web");

    if ( web_config.contains("static_path") ) {
        if ( !web_config.at("static_path").is_string() ) {
            reason = "Config key 'web.static_path' must be a string";
            return false;
        }

        out_config.static_path_ = web_config.at("static_path").get<std::string>();
    } else {
        out_config.static_path_ = "app/public";
    }

    if ( web_config.contains("not_found_page") ) {
        if ( !web_config.at("not_found_page").is_string() ) {
            reason = "Config key 'web.not_found_page' must be a string";
            return false;
        }

        out_config.not_found_page_ =
            web_config.at("not_found_page").get<std::string>();
    } else {
        out_config.not_found_page_ = std::string();
    }

    if ( web_config.contains("cors") ) {
        if ( !web_config.at("cors").is_object() ) {
            reason = "Config key 'web.cors' must be an object";
            return false;
        }

        out_config.cors_ = web_config.at("cors");
    } else {
        out_config.cors_ = json_type::object();
    }

    return true;
}

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_CONFIG_HPP_
