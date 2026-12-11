#ifndef __MINDSTACK_CORE_WEB_DETAIL_TIMER_SCHEDULER_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_TIMER_SCHEDULER_HPP__

#include <atomic>
#include <chrono>
#include <cstddef>
#include <ctime>
#include <functional>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <croncpp.h>
#include <lcy/asio/io_context.hpp>
#include <lcy/asio/system_timer.hpp>
#include <lcy/asio/work_guard.hpp>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class timer_scheduler :
    private noncopyable
{
public:
    typedef std::function<void()> task_type;

private:
    struct cron_task
    {
        cron::cronexpr expr_;
        task_type task_;
        long long deadline_;
    };

    typedef std::multimap<long long, task_type> task_map_type;

public:
    timer_scheduler() :
        timer_(context_), work_guard_(context_) {}

    void add_schedule(long long delay_ms, task_type task)
    {
        tasks_.insert(std::make_pair(now_ms() + delay_ms, std::move(task)));
        arm_timer();
    }

    void add_cron(const std::string& expression, task_type task)
    {
        cron_task entry;
        entry.expr_ = cron::make_cron(normalize_cron_expression(expression));
        entry.task_ = std::move(task);
        entry.deadline_ = next_cron_ms(entry.expr_);

        if ( entry.deadline_ == 0 ) {
            throw std::runtime_error(
                "invalid cron expression: " + expression);
        }

        cron_tasks_.push_back(std::move(entry));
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
        tasks_.clear();
        cron_tasks_.clear();

        timer_.cancel();
        work_guard_.reset();
    }

    static long long now_ms()
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    }

    static std::string normalize_cron_expression(const std::string& expression)
    {
        std::istringstream stream(expression);
        std::string field;
        int count = 0;

        while ( stream >> field ) {
            ++count;
        }

        if ( count == 5 ) {
            return "0 " + expression;
        }

        return expression;
    }

    static long long next_cron_ms(const cron::cronexpr& expr)
    {
        const std::time_t now =
            static_cast<std::time_t>(now_ms() / 1000);
        const std::time_t next = cron::cron_next(expr, now);

        if ( next == cron::INVALID_TIME ) {
            return 0;
        }

        return static_cast<long long>(next) * 1000;
    }

    long long next_deadline() const
    {
        long long deadline = 0;

        if ( !tasks_.empty() ) {
            deadline = tasks_.begin()->first;
        }

        for ( std::size_t i = 0; i < cron_tasks_.size(); ++i ) {
            const long long value = cron_tasks_[i].deadline_;

            if ( value != 0 && ( deadline == 0 || value < deadline ) ) {
                deadline = value;
            }
        }

        return deadline;
    }

    void arm_timer()
    {
        if ( waiting_ ) {
            return;
        }

        const long long deadline = next_deadline();

        if ( deadline == 0 ) {
            return;
        }

        waiting_ = true;
        timer_.expires_at(deadline);

        timer_.async_wait([this](lcy::system::error_code ec) {
            on_timer(ec);
        });
    }

    void on_timer(lcy::system::error_code ec)
    {
        if ( ec ) {
            waiting_ = false;
            return;
        }

        waiting_ = false;

        const long long now = now_ms();

        run_schedule_tasks(now);
        run_cron_tasks(now);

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

        for ( task_map_type::iterator iter = ready.begin();
            iter != ready.end(); ++iter ) {
            try {
                iter->second();
            } catch ( ... ) {
            }
        }
    }

    void run_cron_tasks(long long now)
    {
        for ( std::size_t i = 0; i < cron_tasks_.size(); ++i ) {
            if ( cron_tasks_[i].deadline_ == 0
                || cron_tasks_[i].deadline_ > now ) {
                continue;
            }

            try {
                cron_tasks_[i].task_();
            } catch ( ... ) {
            }

            if ( i < cron_tasks_.size() ) {
                cron_tasks_[i].deadline_ =
                    next_cron_ms(cron_tasks_[i].expr_);
            }
        }
    }

private:
    lcy::asio::io_context context_;
    lcy::asio::system_timer timer_;
    lcy::asio::work_guard work_guard_;
    std::multimap<long long, task_type> tasks_;
    std::vector<cron_task> cron_tasks_;
    std::atomic<bool> running_{false};
    bool waiting_ = false;
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_TIMER_SCHEDULER_HPP__
