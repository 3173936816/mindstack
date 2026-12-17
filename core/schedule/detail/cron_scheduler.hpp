#ifndef __MINDSTACK_CORE_SCHEDULE_DETAIL_CRON_SCHEDULER_HPP__
#define __MINDSTACK_CORE_SCHEDULE_DETAIL_CRON_SCHEDULER_HPP__

#include <list>
#include <ctime>
#include <string>
#include <sstream>
#include <utility>
#include <stdexcept>
#include <functional>

#include <croncpp/croncpp.h>
#include <lcy/asio/system_timer.hpp>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace core
{
namespace schedule
{
namespace detail
{

class cron_scheduler :
    private noncopyable
{
public:
    typedef std::function<void()> task_type;

private:
    struct cron_task
    {
        cron::cronexpr expr;
        task_type task;
        long long deadline;
    };

public:
    void add(const std::string& expression, task_type task)
    {
        cron_task entry;
        entry.expr = cron::make_cron(normalize_cron_expression(expression));
        entry.task = std::move(task);
        entry.deadline = next_cron_ms(entry.expr);

        if ( entry.deadline == 0 ) {
            throw std::runtime_error(
                "invalid cron expression: " + expression);
        }

        tasks_.push_back(std::move(entry));
    }

    long long next_deadline() const
    {
        long long deadline = 0;

        for ( auto iter = tasks_.begin(); iter != tasks_.end(); ++iter ) {
            long long value = iter->deadline;

            if ( value != 0 && ( deadline == 0 || value < deadline ) ) {
                deadline = value;
            }
        }

        return deadline;
    }

    void run_due(long long now)
    {
        for ( auto iter = tasks_.begin(); iter != tasks_.end(); ++iter ) {
            if ( iter->deadline == 0 || iter->deadline > now ) {
                continue;
            }

            try {
                iter->task();
            } catch ( ... ) {
                // nothing to do
            }

            iter->deadline = next_cron_ms(iter->expr);
        }
    }

    void clear()
    {
        tasks_.clear();
    }

private:
    std::string normalize_cron_expression(const std::string& expression) const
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

    long long next_cron_ms(const cron::cronexpr& expr) const
    {
        std::time_t current = static_cast<std::time_t>(
            lcy::asio::system_timer::clock::now() / 1000);
        std::time_t next = cron::cron_next(expr, current);

        if ( next == cron::INVALID_TIME ) {
            return 0;
        }

        return static_cast<long long>(next) * 1000;
    }

private:
    std::list<cron_task> tasks_;
};

}   // namespace detail
}   // namespace schedule
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_SCHEDULE_DETAIL_CRON_SCHEDULER_HPP__
