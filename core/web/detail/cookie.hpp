#ifndef _MINDSTACK_CORE_WEB_DETAIL_COOKIE_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_COOKIE_HPP_

#include <string>

#include "mindstack/core/json.hpp"
#include "mindstack/core/util/string.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

inline void parse_cookies(const std::string& header, json_type& out)
{
    out = json_type::object();

    std::size_t begin = 0;

    while ( begin < header.size() ) {
        std::size_t end = header.find(';', begin);

        if ( end == std::string::npos ) {
            end = header.size();
        }

        std::string item = util::trim(
            header.substr(begin, end - begin));

        if ( !item.empty() ) {
            std::size_t equal = item.find('=');

            if ( equal == std::string::npos ) {
                out[item] = std::string();
            } else {
                std::string name =
                    util::trim(item.substr(0, equal));
                std::string value =
                    util::trim(item.substr(equal + 1));

                if ( value.size() >= 2
                        && value.front() == '"'
                        && value.back() == '"' ) {
                    value = value.substr(1, value.size() - 2);
                }

                if ( !name.empty() ) {
                    out[name] = value;
                }
            }
        }

        begin = end + 1;
    }
}

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_COOKIE_HPP_
