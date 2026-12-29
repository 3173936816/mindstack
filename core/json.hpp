#ifndef _MINDSTACK_CORE_JSON_HPP_
#define _MINDSTACK_CORE_JSON_HPP_

#include <string>
#include <fstream>

#include <nlohmann/json.hpp>

namespace mindstack
{

typedef nlohmann::json json_type;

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

inline void merge_json_object(json_type& dst, const json_type& src)
{
    if ( !src.is_object() ) {
        return;
    }

    for ( auto iter = src.begin(); iter != src.end(); ++iter ) {
        dst[iter.key()] = iter.value();
    }
}

}   // namespace mindstack

#endif  // _MINDSTACK_CORE_JSON_HPP_