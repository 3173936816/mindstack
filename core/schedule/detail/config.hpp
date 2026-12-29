#ifndef _MINDSTACK_CORE_SCHEDULE_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_SCHEDULE_DETAIL_CONFIG_HPP_

#include <string>
#include <vector>
#include <utility>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace schedule
{
namespace detail
{

struct task
{
    bool enable_;
    std::string name_;
    std::string cron_expr_;
};

struct config
{
    bool enable_;
    std::vector<task> tasks_;
};

const task* find_task_config(const config& cfg, const std::string& name)
{
    for ( auto& task_config : cfg.tasks_ ) {
        if ( task_config.name_ == name ) {
            return &task_config;
        }
    }
    return 0;
}

inline bool load_config_from_json(const json_type& jconfig,
    config& out_config, std::string& reason)
{
    if ( !jconfig.is_object() ) {
        reason = "Config must be an object";
        return false;
    }

    if ( !jconfig.contains("schedule") ) {
        reason = "Missing config key: 'schedule'";
        return false;
    }

    if ( !jconfig.at("schedule").is_object() ) {
        reason = "Config key 'schedule' must be an object";
        return false;
    }

    const json_type& schedule_config = jconfig.at("schedule");

    if ( schedule_config.contains("enable") ) {
        if ( !schedule_config.at("enable").is_boolean() ) {
            reason = "Config key 'schedule.enable' must be a boolean";
            return false;
        }
        out_config.enable_ = schedule_config.at("enable").get<bool>();
    } else {
        out_config.enable_ = true;
    }

    if ( !schedule_config.contains("cron_tasks") ) {
        reason = "Missing config key: 'schedule.cron_tasks'";
        return false;
    }

    if ( !schedule_config.at("cron_tasks").is_array() ) {
        reason = "Config key 'schedule.cron_tasks' must be an array";
        return false;
    }

    const json_type& jtasks = schedule_config.at("cron_tasks");
    out_config.tasks_.clear();

    for ( std::size_t i = 0; i < jtasks.size(); ++i ) {
        const std::string path =
            "schedule.cron_tasks[" + std::to_string(i) + "]";
        const json_type& jtask = jtasks.at(i);

        if ( !jtask.is_object() ) {
            reason = "Config key '" + path + "' must be an object";
            return false;
        }

        task task_config;

        if ( !jtask.contains("name") ) {
            reason = "Missing config key: '" + path + ".name'";
            return false;
        }
        if ( !jtask.at("name").is_string() ) {
            reason = "Config key '" + path + ".name' must be a string";
            return false;
        }
        task_config.name_ = jtask.at("name").get<std::string>();

        if ( jtask.contains("enable") ) {
            if ( !jtask.at("enable").is_boolean() ) {
                reason = "Config key '" + path + ".enable' must be a boolean";
                return false;
            }
            task_config.enable_ = jtask.at("enable").get<bool>();
        } else {
            task_config.enable_ = true;
        }

        if ( !jtask.contains("cron_expr") ) {
            reason = "Missing config key: '" + path + ".cron_expr'";
            return false;
        }
        if ( !jtask.at("cron_expr").is_string() ) {
            reason = "Config key '" + path + ".cron_expr' must be a string";
            return false;
        }
        task_config.cron_expr_ = jtask.at("cron_expr").get<std::string>();

        out_config.tasks_.push_back(std::move(task_config));
    }

    return true;
}

}   // namespace detail
}   // namespace schedule
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_SCHEDULE_DETAIL_CONFIG_HPP_
