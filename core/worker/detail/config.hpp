#ifndef _MINDSTACK_CORE_WORKER_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_CONFIG_HPP_

#include <string>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace worker
{
namespace detail
{

struct config
{
    std::size_t thread_count_;
};

inline bool load_config_from_json(const json_type& jconfig,
    config& out_config, std::string& reason)
{
    if ( !jconfig.is_object() ) {
        reason = "Config must be an object";
        return false;
    }

    if ( !jconfig.contains("worker") ) {
        reason = "Missing config key: 'worker'";
        return false;
    }

    if ( !jconfig.at("worker").is_object() ) {
        reason = "Config key 'worker' must be an object";
        return false;
    }

    const json_type& worker_config = jconfig.at("worker");

    if ( worker_config.contains("thread_count") ) {
        const json_type& jthread_count = worker_config.at("thread_count");

        if ( !jthread_count.is_number_unsigned()
            && !jthread_count.is_number_integer() ) {
            reason = "Config key 'worker.thread_count' must be a positive integer";
            return false;
        }

        long long thread_count = jthread_count.get<long long>();

        if ( thread_count <= 0 ) {
            reason = "Config key 'worker.thread_count' must be a positive integer";
            return false;
        }

        out_config.thread_count_ = static_cast<std::size_t>(thread_count);
    } else {
        // default thread count 1
        out_config.thread_count_ = 1;
    }

    return true;
}

}   // namespace detail
}   // namespace worker
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_CONFIG_HPP_
