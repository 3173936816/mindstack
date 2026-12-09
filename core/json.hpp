#ifndef __MINDSTACK_CORE_JSON_HPP__
#define __MINDSTACK_CORE_JSON_HPP__

#include <string>
#include <fstream>
#include <utility>
#include <nlohmann/json.hpp>

namespace mindstack
{
namespace core
{

typedef nlohmann::json json_type;

inline void merge_json(json_type& dst, const json_type& src)
{
    if ( !dst.is_object() || !src.is_object() ) {
        dst = src;
        return;
    }

    for ( auto iter = src.begin(); iter != src.end(); ++iter ) {
        json_type::iterator found = dst.find(iter.key());

        if ( found != dst.end() && found->is_object() && iter.value().is_object() ) {
            merge_json(*found, iter.value());
        } else {
            dst[iter.key()] = iter.value();
        }
    }
}

inline bool load_json_file(const std::string& file, json_type& out)
{
    std::ifstream stream(file.c_str());

    if ( !stream.is_open() ) {
        return false;
    }

    stream >> std::ws;

    if ( stream.eof() ) {
        return false;
    }

    stream >> out;
    return true;
}

inline bool json_cast(const std::string& str, json_type& out)
{
    json_type result = json_type::parse(str, 0, false);

    if ( result.is_discarded() ) {
        out = json_type();
        return false;
    }

    out = std::move(result);
    return true;
}

}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_JSON_HPP__