#ifndef _MINDSTACK_CORE_SCHEDULE_DETAIL_TIMER_SCHEDULER_HPP_
#define _MINDSTACK_CORE_SCHEDULE_DETAIL_TIMER_SCHEDULER_HPP_

#include <map>
#include <list>
#include <atomic>
#include <string>
#include <cstddef>
#include <utility>
#include <functional>

#include <lcy/asio/io_context.hpp>
#include <lcy/asio/work_guard.hpp>
#include <lcy/asio/system_timer.hpp>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/worker/worker.hpp"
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
    typedef std::multimap<
        long long,
        task_type
    > task_map_type;

public:
    timer_scheduler() :
        timer_(context_), work_guard_(context_),
        running_(false), waiting_(false), wait_deadline_(0) {}

    void add_schedule(long long delay_ms, task_type task)
    {
        long long now = lcy::asio::system_timer::clock::now();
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

        timer_.async_wait(std::bind(
            &timer_scheduler::on_timer, this, deadline, std::placeholders::_1));
    }

    void on_timer(long long deadline, lcy::system::error_code ec)
    {
        if ( ec ) {
            if ( waiting_ && wait_deadline_ == deadline ) {
                waiting_ = false;
            }

            return;
        }

        waiting_ = false;

        long long now = lcy::asio::system_timer::clock::now();

        std::list<task_type> ready;

        take_schedule_tasks(now, ready);
        cron_scheduler_.take_due(now, ready);

        for ( auto iter = ready.begin(); iter != ready.end(); ++iter ) {
            MINDSTACK_WROKER_WORKERS().post(std::move(*iter));
        }

        arm_timer();
    }

    void take_schedule_tasks(long long now, std::list<task_type>& out)
    {
        task_map_type ready;

        while ( !tasks_.empty() && tasks_.begin()->first <= now ) {
            ready.insert(std::make_pair(tasks_.begin()->first,
                std::move(tasks_.begin()->second)));
            tasks_.erase(tasks_.begin());
        }

        for ( auto iter = ready.begin(); iter != ready.end(); ++iter ) {
            out.push_back(std::move(iter->second));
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

#endif  // _MINDSTACK_CORE_SCHEDULE_DETAIL_TIMER_SCHEDULER_HPP_
