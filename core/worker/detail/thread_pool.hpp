#ifndef _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_

#include <list>
#include <thread>
#include <memory>
#include <cstddef>
#include <utility>
#include <functional>

#include <lcy/asio/io_context.hpp>
#include <lcy/asio/work_guard.hpp>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace core
{
namespace worker
{
namespace detail
{

class thread_pool :
    private noncopyable
{
public:
    typedef std::function<void()> task_type;

public:
    explicit thread_pool(std::size_t thread_num = 1) :
        work_guard_(ioc_),
        running_(false),
        thread_num_(thread_num == 0 ? 1 : thread_num) {}

    ~thread_pool()
    {
        stop();
    }

    void set_thread_num(std::size_t thread_num)
    {
        if ( running_ ) {
            return;
        }

        thread_num_ = thread_num == 0 ? 1 : thread_num;
    }

    std::size_t get_thread_num() const
    {
        return thread_num_;
    }

    void start()
    {
        if ( running_ ) {
            return;
        }

        running_ = true;

        for ( std::size_t i = 0; i < thread_num_; ++i ) {
            threads_.push_back(std::thread(
                std::bind(&thread_pool::run_thread, this)));
        }
    }

    void stop()
    {
        if ( !running_ ) {
            return;
        }

        work_guard_.reset();

        for ( auto iter = threads_.begin(); iter != threads_.end(); ++iter ) {
            if ( iter->joinable() ) {
                iter->join();
            }
        }

        threads_.clear();
        running_ = false;
    }

    void post(task_type task)
    {
        if ( !task ) {
            return;
        }

        lcy::asio::post(ioc_, std::bind(
            &thread_pool::handle_task, this, std::move(task)));
    }

private:
    void run_thread()
    {
        ioc_.run();
    }

    void handle_task(task_type task)
    {
        try {
            task();
        } catch ( ... ) {
            // keep the worker thread alive
        }
    }

private:
    lcy::asio::io_context ioc_;
    lcy::asio::work_guard work_guard_;

    bool running_;
    std::size_t thread_num_;
    std::list<std::thread> threads_;
};

}   // namespace detail
}   // namespace worker
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_
