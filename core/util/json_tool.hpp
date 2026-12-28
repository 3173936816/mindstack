#ifndef _MINDSTACK_CORE_UTIL_JSON_TOOL_HPP_
#define _MINDSTACK_CORE_UTIL_JSON_TOOL_HPP_

#include <string>
#include <fstream>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace util
{

inline bool json_cast(const std::string& text, json_type& out_json)
{
    out_json = json_type::parse(text, 0, false);
    return !out_json.is_discarded();
}

inline bool read_json_file(const std::string& path, json_type& out_json)
{
    std::ifstream f(path);
    if ( !f.is_open() ) {
        return false;
    }
    out_json = json_type::parse(f);
    return !out_json.is_discarded();
}

}   // namespace util
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTIL_JSON_TOOL_HPP_