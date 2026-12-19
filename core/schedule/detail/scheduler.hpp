#ifndef _MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULER_HPP_
#define _MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULER_HPP_

#include <string>
#include <thread>
#include <utility>
#include <stdexcept>
#include <functional>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/util/thread_name.hpp"
#include "mindstack/core/schedule/detail/timer_scheduler.hpp"

namespace mindstack
{
namespace core
{
namespace schedule
{
namespace detail
{

class scheduler :
    private noncopyable
{
public:
    typedef timer_scheduler::task_type task_type;

private:
    friend scheduler& fetch_scheduler();
    scheduler() : enabled_(false) {}

public:
    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "schedule::scheduler::load_config_from_json : json is not object");
        }

        auto iter = json.find("schedule");

        if ( iter == json.end() ) {
            config_ = json_type::object();
            enabled_ = false;
            return;
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "schedule::scheduler::load_config_from_json : 'schedule' must be an object");
        }

        config_ = *iter;

        auto enable_iter = config_.find("enable");

        if ( enable_iter == config_.end() || !enable_iter->is_boolean() ) {
            enabled_ = false;
            return;
        }

        enabled_ = enable_iter->get<bool>();
    }

    const json_type& get_config() const
    {
        return config_;
    }

    void add_schedule(long long delay_ms, task_type task)
    {
        timer_scheduler_.add_schedule(delay_ms, std::move(task));
    }

    void add_cron(const std::string& expression, task_type task)
    {
        timer_scheduler_.add_cron(expression, std::move(task));
    }

    void start()
    {
        if ( enabled_ ) {
            thread_ = std::thread([this](){
                ::mindstack::core::util::set_thread_name("schedule");
                schedule();
            });
        }
    }

    void stop()
    {
        if ( enabled_ ) {
            stop_schedule();

            if ( thread_.joinable() ) {
                thread_.join();
            }
        }
    }

private:
    void schedule()
    {
        timer_scheduler_.run();
    }

    void stop_schedule()
    {
        timer_scheduler_.stop();
    }

private:
    json_type config_;

    bool enabled_;
    timer_scheduler timer_scheduler_;
    std::thread thread_;
};

inline scheduler& fetch_scheduler()
{
    static scheduler m;
    return m;
}

}   // namespace detail
}   // namespace schedule
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULER_HPP_
