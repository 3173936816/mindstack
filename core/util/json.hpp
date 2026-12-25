#ifndef _MINDSTACK_CORE_UTIL_JSON_HPP_
#define _MINDSTACK_CORE_UTIL_JSON_HPP_

#include <string>
#include <fstream>
#include <utility>
#include <stdexcept>
#include <iterator>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace util
{

inline void merge_json(json_type& dst, const json_type& src)
{
    if ( !dst.is_object() || !src.is_object() ) {
        dst = src;
        return;
    }

    for ( auto iter = src.begin(); iter != src.end(); ++iter ) {
        auto found = dst.find(iter.key());

        if ( found != dst.end() && found->is_object() && iter.value().is_object() ) {
            merge_json(*found, iter.value());
        } else {
            dst[iter.key()] = iter.value();
        }
    }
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

inline bool load_json_file(const std::string& file, json_type& out,
    std::string* error = 0)
{
    std::ifstream stream(file.c_str());

    if ( !stream.is_open() ) {
        if ( error ) {
            *error = "cannot open file : " + file;
        }
        return false;
    }

    std::string content(
        ( std::istreambuf_iterator<char>(stream) ),
        std::istreambuf_iterator<char>());

    if ( content.find_first_not_of(" \t\r\n") == std::string::npos ) {
        if ( error ) {
            *error = "file is empty : " + file;
        }
        return false;
    }

    if ( !json_cast(content, out) ) {
        if ( error ) {
            *error = "invalid json : " + file;
        }
        return false;
    }

    return true;
}

inline const json_type& require_object(const json_type& value,
    const std::string& context)
{
    if ( !value.is_object() ) {
        throw std::runtime_error(context + " : json is not object");
    }

    return value;
}

inline const json_type* find_object(const json_type& cfg,
    const std::string& key, const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        return 0;
    }

    if ( !iter->is_object() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be an object");
    }

    return &(*iter);
}

inline const json_type& require_object(const json_type& cfg,
    const std::string& key, const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        throw std::runtime_error(
            context + " : missing '" + key + "'");
    }

    if ( !iter->is_object() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be an object");
    }

    return *iter;
}

inline const json_type& require_array(const json_type& cfg,
    const std::string& key, const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        throw std::runtime_error(
            context + " : missing '" + key + "'");
    }

    if ( !iter->is_array() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be an array");
    }

    return *iter;
}

inline std::string require_string(const json_type& cfg,
    const std::string& key, const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        throw std::runtime_error(
            context + " : missing '" + key + "'");
    }

    if ( !iter->is_string() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a string");
    }

    return iter->get<std::string>();
}

inline std::string get_string(const json_type& cfg,
    const std::string& key, const std::string& default_value,
    const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        return default_value;
    }

    if ( !iter->is_string() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a string");
    }

    return iter->get<std::string>();
}

inline bool require_bool(const json_type& cfg,
    const std::string& key, const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        throw std::runtime_error(
            context + " : missing '" + key + "'");
    }

    if ( !iter->is_boolean() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a boolean");
    }

    return iter->get<bool>();
}

inline bool get_bool(const json_type& cfg,
    const std::string& key, bool default_value,
    const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        return default_value;
    }

    if ( !iter->is_boolean() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a boolean");
    }

    return iter->get<bool>();
}

inline long long require_integer(const json_type& cfg,
    const std::string& key, const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        throw std::runtime_error(
            context + " : missing '" + key + "'");
    }

    if ( !iter->is_number_integer() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be an integer");
    }

    return iter->get<long long>();
}

inline long long get_integer(const json_type& cfg,
    const std::string& key, long long default_value,
    const std::string& context)
{
    auto iter = cfg.find(key);

    if ( iter == cfg.end() ) {
        return default_value;
    }

    if ( !iter->is_number_integer() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be an integer");
    }

    return iter->get<long long>();
}

inline void check_integer_range(long long value,
    const std::string& key, long long min_value, long long max_value,
    const std::string& context)
{
    if ( value < min_value || value > max_value ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be in range "
            + std::to_string(min_value) + ".." + std::to_string(max_value));
    }
}

inline long long require_integer_in_range(const json_type& cfg,
    const std::string& key, long long min_value, long long max_value,
    const std::string& context)
{
    const long long value = require_integer(cfg, key, context);

    check_integer_range(value, key, min_value, max_value, context);
    return value;
}

inline long long get_integer_in_range(const json_type& cfg,
    const std::string& key, long long default_value,
    long long min_value, long long max_value,
    const std::string& context)
{
    const long long value = get_integer(cfg, key, default_value, context);

    check_integer_range(value, key, min_value, max_value, context);
    return value;
}

}   // namespace util
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTIL_JSON_HPP_
