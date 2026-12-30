#ifndef _MINDSTACK_CORE_SCHEDULE_CRON_SCHEDULER_HPP_
#define _MINDSTACK_CORE_SCHEDULE_CRON_SCHEDULER_HPP_

#include <list>
#include <ctime>
#include <chrono>
#include <string>
#include <memory>
#include <utility>
#include <functional>
#include <stdexcept>

#include <croncpp.h>
#include <lcy/system/error.hpp>
#include <lcy/asio/io_context.hpp>
#include <lcy/asio/system_timer.hpp>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/schedule/detail/cron_task_base.hpp"

namespace mindstack
{
namespace schedule
{
namespace detail
{

class cron_scheduler :
    private noncopyable
{
private:
    struct cron_task
    {
        typedef std::shared_ptr<cron_task> sptr_type;

        std::string name_;
        cron::cronexpr expr_;
        cron_task_base::sptr_type task_;
        lcy::asio::system_timer timer_;

        explicit cron_task(lcy::asio::io_context& context) :
            timer_(context) {}
    };

public:
    explicit cron_scheduler(lcy::asio::io_context& context) :
        cron_context_(context) {}

    void add_cron_task(std::string task_name,
        std::string expr_str, cron_task_base::sptr_type task_base)
    {
        cron_task::sptr_type task = std::make_shared<cron_task>(cron_context_);

        task->name_ = std::move(task_name);
        task->expr_ = cron::make_cron(expr_str);
        task->task_ = std::move(task_base);

        tasks_.push_back(task);
        start_task_timer(task);
    }

private:
    void start_task_timer(cron_task::sptr_type task)
    {
        std::time_t now = std::chrono::system_clock::to_time_t(
            std::chrono::system_clock::now());
        std::time_t next = cron::cron_next(task->expr_, now);

        if ( next == cron::INVALID_TIME ) {
            throw std::runtime_error("cron task " + task->name_ + " use invalid expr");
        }

        long long expiry_ms = next * 1000;

        task->timer_.expires_at(expiry_ms);
        task->timer_.async_wait(std::bind(
            &cron_scheduler::trigger_cron_task, this, task, std::placeholders::_1));
    }

    void trigger_cron_task(cron_task::sptr_type task, lcy::system::error_code ec)
    {
        if ( ec ) {
            MINDSTACK_LOG_WARN("root",
                "cron task {} run error : {}", task->name_, ec.message());
            return;
        }

        MINDSTACK_WORKER_POST([this, task](){
            do_cron_task(task);
        });
    }

    void do_cron_task(cron_task::sptr_type task)
    {
        if ( task->task_ ) {
            (*task->task_)();
        }

        lcy::asio::post(cron_context_, [this, task](){
            start_task_timer(task);
        });
    }

private:
    lcy::asio::io_context& cron_context_;
    std::list<cron_task::sptr_type> tasks_;
};

}   // namespace detail
}   // namespace schedule
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_SCHEDULE_CRON_SCHEDULER_HPP_
