#ifndef _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_

#include <cstddef>
#include <thread>
#include <vector>
#include <utility>
#include <functional>

#include <lcy/asio/asio.hpp>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace worker
{
namespace detail
{

class thread_pool :
    private noncopyable
{
public:
    typedef std::function<void()> task_func_type;

public:
    thread_pool() : thread_num_(1), task_guard_(task_context_) {}

    void set_thread_num(std::size_t num)
    {
        thread_num_ = num;
    }

    void post(task_func_type task_func)
    {
        lcy::asio::post(task_context_, std::move(task_func));
    }

    void start()
    {
        for ( std::size_t i = 0; i < thread_num_; ++i ) {
            threads_.emplace_back(std::thread([this]() {
                task_context_.run();
            }));
        }
    }

    void stop()
    {
        lcy::asio::post(task_context_, [this]() {
            task_guard_.reset();
        });

        for ( auto& th : threads_ ) {
            if ( th.joinable() ) {
                th.join();
            }
        }

        threads_.clear();
    }

private:
    std::size_t thread_num_;
    std::vector<std::thread> threads_;
    lcy::asio::io_context task_context_;
    lcy::asio::work_guard task_guard_;
};

}   // namespace detail
}   // namespace worker
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_