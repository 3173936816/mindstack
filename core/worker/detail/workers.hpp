#ifndef _MINDSTACK_CORE_WORKER_DETAIL_WORKERS_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_WORKERS_HPP_

#include <string>
#include <limits>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include "mindstack/core/json.hpp"
#include "mindstack/core/util/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/worker/detail/thread_pool.hpp"

namespace mindstack
{
namespace worker
{
namespace detail
{

class workers :
    private noncopyable
{
public:
    typedef thread_pool::task_type task_type;

public:
    workers() : config_(json_type::object()) {}

    void load_config_from_json(const json_type& json)
    {
        const std::string context =
            "worker::workers::load_config_from_json";

        util::require_object(json, context);

        const json_type* worker = util::find_object(json, "worker", context);

        if ( !worker ) {
            config_ = json_type::object();
            return;
        }

        config_ = *worker;

        if ( !config_.contains("worker_thread_num") ) {
            return;
        }

        const long long thread_num = util::require_integer_in_range(
            config_, "worker_thread_num", 1,
            std::numeric_limits<int>::max(), context);

        thread_pool_.set_thread_num(static_cast<std::size_t>(thread_num));
    }

    const json_type& get_config() const
    {
        return config_;
    }

    void start()
    {
        thread_pool_.start();
    }

    void stop()
    {
        thread_pool_.stop();
    }

    void post(task_type task)
    {
        thread_pool_.post(std::move(task));
    }

private:
    json_type config_;
    thread_pool thread_pool_;
};

inline workers& fetch_workers()
{
    static workers m;
    return m;
}

}   // namespace detail
}   // namespace worker
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_WORKERS_HPP_
