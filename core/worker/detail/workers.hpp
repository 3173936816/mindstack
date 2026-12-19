#ifndef _MINDSTACK_CORE_WORKER_DETAIL_WORKERS_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_WORKERS_HPP_

#include <string>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/worker/detail/thread_pool.hpp"

namespace mindstack
{
namespace core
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
    workers() :
        config_(json_type::object()),
        thread_pool_(1) {}

    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "worker::workers::load_config_from_json : json is not object");
        }

        auto iter = json.find("worker");

        if ( iter == json.end() ) {
            config_ = json_type::object();
            return;
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "worker::workers::load_config_from_json : 'worker' must be an object");
        }

        config_ = *iter;

        auto num_iter = config_.find("worker_thread_num");

        if ( num_iter == config_.end() ) {
            return;
        }

        if ( !num_iter->is_number_integer() ) {
            throw std::runtime_error(
                "worker::workers::load_config_from_json : 'worker_thread_num' must be an integer");
        }

        int thread_num = num_iter->get<int>();

        if ( thread_num <= 0 ) {
            throw std::runtime_error(
                "worker::workers::load_config_from_json : 'worker_thread_num' must be positive");
        }

        thread_pool_.set_thread_num(static_cast<std::size_t>(thread_num));
    }

    const json_type& get_config() const
    {
        return config_;
    }

    std::size_t get_thread_num() const
    {
        return thread_pool_.get_thread_num();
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
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_WORKERS_HPP_
