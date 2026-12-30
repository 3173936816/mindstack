#ifndef _MINDSTACK_CORE_JSON_HPP_
#define _MINDSTACK_CORE_JSON_HPP_

#include <string>
#include <fstream>
#include <cstddef>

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

inline void merge_json(json_type& dst, const json_type& src)
{
    if ( !dst.is_object() || !src.is_object() ) {
        dst = src;
        return;
    }

    for ( auto iter = src.begin(); iter != src.end(); ++iter ) {
        auto found = dst.find(iter.key());

        if ( found != dst.end() && found->is_object()
            && iter.value().is_object() ) {
            merge_json(*found, iter.value());
        } else {
            dst[iter.key()] = iter.value();
        }
    }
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

inline const json_type& get_json_object(const json_type& cfg,
    const std::string& key)
{
    static const json_type empty = json_type::object();

    if ( !cfg.is_object() || !cfg.contains(key)
        || !cfg.at(key).is_object() ) {
        return empty;
    }

    return cfg.at(key);
}

inline std::size_t get_json_array_size(const json_type& cfg,
    const std::string& key)
{
    if ( !cfg.is_object() || !cfg.contains(key)
        || !cfg.at(key).is_array() ) {
        return 0;
    }

    return cfg.at(key).size();
}

}   // namespace mindstack

#endif  // _MINDSTACK_CORE_JSON_HPP_