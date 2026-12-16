#ifndef __MINDSTACK_CORE_SCHEDULE_DETAIL_TIMER_SCHEDULER_HPP__
#define __MINDSTACK_CORE_SCHEDULE_DETAIL_TIMER_SCHEDULER_HPP__

#include <atomic>
#include <chrono>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <utility>

#include <lcy/asio/io_context.hpp>
#include <lcy/asio/system_timer.hpp>
#include <lcy/asio/work_guard.hpp>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/schedule/detail/cron_scheduler.hpp"

namespace mindstack
{
namespace core
{
namespace schedule
{
namespace detail
{

class timer_scheduler :
    private noncopyable
{
public:
    typedef std::function<void()> task_type;

private:
    typedef std::multimap<long long, task_type> task_map_type;

public:
    timer_scheduler() :
        timer_(context_), work_guard_(context_),
        running_(false), waiting_(false), wait_deadline_(0) {}

    void add_schedule(long long delay_ms, task_type task)
    {
        long long now = std::chrono::time_point_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now()).time_since_epoch().count();
        tasks_.insert(std::make_pair(now + delay_ms, std::move(task)));
        arm_timer();
    }

    void add_cron(const std::string& expression, task_type task)
    {
        cron_scheduler_.add(expression, std::move(task));
        arm_timer();
    }

    void run()
    {
        if ( running_.exchange(true) ) {
            return;
        }

        arm_timer();

        context_.run();
        running_.store(false);
    }

    void stop()
    {
        lcy::asio::post(context_, [this]() {
            reset();
            context_.stop();
        });
    }

private:
    void reset()
    {
        waiting_ = false;
        wait_deadline_ = 0;
        tasks_.clear();
        cron_scheduler_.clear();

        timer_.cancel();
        work_guard_.reset();
    }

    long long next_deadline() const
    {
        long long deadline = 0;

        if ( !tasks_.empty() ) {
            deadline = tasks_.begin()->first;
        }

        long long cron_deadline = cron_scheduler_.next_deadline();

        if ( cron_deadline != 0 && ( deadline == 0 || cron_deadline < deadline ) ) {
            deadline = cron_deadline;
        }

        return deadline;
    }

    void arm_timer()
    {
        long long deadline = next_deadline();

        if ( deadline == 0 ) {
            return;
        }

        if ( waiting_ ) {
            if ( deadline >= wait_deadline_ ) {
                return;
            }

            timer_.cancel();
        }

        waiting_ = true;
        wait_deadline_ = deadline;
        timer_.expires_at(deadline);

        timer_.async_wait([this, deadline](lcy::system::error_code ec) {
            on_timer(ec, deadline);
        });
    }

    void on_timer(lcy::system::error_code ec, long long deadline)
    {
        if ( ec ) {
            if ( waiting_ && wait_deadline_ == deadline ) {
                waiting_ = false;
            }

            return;
        }

        waiting_ = false;

        long long now = std::chrono::time_point_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now()).time_since_epoch().count();

        run_schedule_tasks(now);
        cron_scheduler_.run_due(now);

        arm_timer();
    }

    void run_schedule_tasks(long long now)
    {
        task_map_type ready;

        while ( !tasks_.empty() && tasks_.begin()->first <= now ) {
            ready.insert(std::make_pair(tasks_.begin()->first,
                std::move(tasks_.begin()->second)));
            tasks_.erase(tasks_.begin());
        }

        for ( auto iter = ready.begin(); iter != ready.end(); ++iter ) {
            try {
                iter->second();
            } catch ( ... ) {
                // nothing to do
            }
        }
    }

private:
    lcy::asio::io_context context_;
    lcy::asio::system_timer timer_;
    lcy::asio::work_guard work_guard_;
    std::multimap<long long, task_type> tasks_;
    cron_scheduler cron_scheduler_;
    std::atomic<bool> running_;
    bool waiting_;
    long long wait_deadline_;
};

}   // namespace detail
}   // namespace schedule
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_SCHEDULE_DETAIL_TIMER_SCHEDULER_HPP__
