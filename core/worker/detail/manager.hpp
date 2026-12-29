#ifndef _MINDSTACK_CORE_WORKER_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_MANAGER_HPP_

#include <string>
#include <utility>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/worker/detail/thread_pool.hpp"

namespace mindstack
{
namespace worker
{
namespace detail
{

class manager :
    private noncopyable
{
private:
    manager() {}

public:
    typedef thread_pool::task_type task_type;

    static manager& instance()
    {
        static manager m;
        return m;
    }

    void load_from_json(const json_type& jconfig)
    {
        if ( !jconfig.is_object() ) {
            throw std::runtime_error("Config must be an object");
        }

        if ( !jconfig.contains("worker") ) {
            return;
        }

        const json_type& worker_config = jconfig.at("worker");

        if ( !worker_config.is_object() ) {
            throw std::runtime_error(
                "Config key 'worker' must be an object");
        }

        if ( !worker_config.contains("thread_count") ) {
            return;
        }

        const json_type& jthread_count = worker_config.at("thread_count");

        if ( !jthread_count.is_number_unsigned()
            && !jthread_count.is_number_integer() ) {
            throw std::runtime_error(
                "Config key 'worker.thread_count' must be a positive integer");
        }

        long long thread_count = jthread_count.get<long long>();

        if ( thread_count <= 0 ) {
            throw std::runtime_error(
                "Config key 'worker.thread_count' must be a positive integer");
        }

        thread_pool_.set_thread_num(static_cast<std::size_t>(thread_count));
    }

    void post(task_type task)
    {
        thread_pool_.post(std::move(task));
    }

    void start()
    {
        thread_pool_.start();
    }

    void stop()
    {
        thread_pool_.stop();
    }

private:
    thread_pool thread_pool_;
};

}   // namespace detail
}   // namespace worker
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_MANAGER_HPP_
