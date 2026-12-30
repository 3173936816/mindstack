#ifndef _MINDSTACK_CORE_SCHEDULE_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_SCHEDULE_DETAIL_MANAGER_HPP_

#include <list>
#include <string>
#include <thread>
#include <utility>
#include <stdexcept>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/schedule/detail/config.hpp"
#include "mindstack/core/schedule/detail/cron_task_base.hpp"
#include "mindstack/core/schedule/detail/cron_scheduler.hpp"

namespace mindstack
{
namespace schedule
{
namespace detail
{

class manager :
    private noncopyable
{
private:
    manager() : work_guard_(timer_context_),
        cron_scheduler_(timer_context_) {}

public:
    static manager& instance()
    {
        static manager m;
        return m;
    }

    const config& get_config() const
    {
        return config_;
    }

    void load_from_json(const json_type& jconfig)
    {
        std::string reason;

        if ( !load_config_from_json(jconfig, config_, reason) ) {
            throw std::runtime_error(reason);
        }

        for ( auto& task : tasks_ ) {
            if ( !find_task_config(config_, task->name()) ) {
                throw std::runtime_error(
                    std::string("Cannot find config for cron task: ") + task->name());
            }
        }

        if ( !config_.enable_ ) {
            return;
        }

        for ( auto& task : tasks_ ) {
            const detail::task* task_config =
                find_task_config(config_, task->name());

            if ( !task_config->enable_ ) {
                continue;
            }

            cron_scheduler_.add_cron_task(
                task_config->cron_expr_, task);
        }
    }

    int register_cron_task(std::shared_ptr<cron_task_base> task)
    {
        if ( !task ) {
            return -1;
        }

        tasks_.push_back(std::move(task));

        return 0;
    }

    void start()
    {
        if ( !config_.enable_ ) {
            return;
        }

        thread_ = std::thread([this]() {
            timer_context_.run();
        });
    }

    void stop()
    {
        if ( !config_.enable_ ) {
            return;
        }

        timer_context_.stop();

        if ( thread_.joinable() ) {
            thread_.join();
        }
    }

private:
    config config_;

    std::thread thread_;
    std::list<std::shared_ptr<cron_task_base> > tasks_;
    lcy::asio::io_context timer_context_;
    lcy::asio::work_guard work_guard_;
    cron_scheduler cron_scheduler_;
};

}   // namespace detail
}   // namespace schedule
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_SCHEDULE_DETAIL_MANAGER_HPP_
