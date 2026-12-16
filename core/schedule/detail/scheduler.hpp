#ifndef __MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULER_HPP__
#define __MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULER_HPP__

#include <stdexcept>
#include <string>
#include <utility>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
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
    scheduler() : enabled_(true) {}

public:
    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "schedule::scheduler::load_config_from_json : json is not object");
        }

        auto iter = json.find("schedule");

        if ( iter == json.end() ) {
            enabled_ = true;
            return;
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "schedule::scheduler::load_config_from_json : 'schedule' must be an object");
        }

        auto enable_iter = iter->find("enable");

        if ( enable_iter == iter->end() || !enable_iter->is_boolean() ) {
            enabled_ = true;
            return;
        }

        enabled_ = enable_iter->get<bool>();
    }

    bool schedule_enabled() const
    {
        return enabled_;
    }

    void add_schedule(long long delay_ms, task_type task)
    {
        timer_scheduler_.add_schedule(delay_ms, std::move(task));
    }

    void add_cron(const std::string& expression, task_type task)
    {
        timer_scheduler_.add_cron(expression, std::move(task));
    }

    void schedule()
    {
        timer_scheduler_.run();
    }

    void stop_schedule()
    {
        timer_scheduler_.stop();
    }

private:
    bool enabled_;
    timer_scheduler timer_scheduler_;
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

#endif  // __MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULER_HPP__
