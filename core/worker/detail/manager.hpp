#ifndef _MINDSTACK_CORE_WORKER_DETAIL_MANAGER_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_MANAGER_HPP_

#include <string>
#include <utility>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/worker/detail/config.hpp"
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
    typedef thread_pool::task_func_type task_func_type;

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

        thread_pool_.set_thread_num(config_.thread_count_);
    }

    void post(task_func_type task_func)
    {
        thread_pool_.post(std::move(task_func));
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
    config config_;
    thread_pool thread_pool_;
};

}   // namespace detail
}   // namespace worker
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_MANAGER_HPP_
