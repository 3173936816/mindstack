#ifndef _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_
#define _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_

#include <list>
#include <thread>
#include <memory>
#include <string>
#include <cstddef>
#include <utility>
#include <functional>

#include <lcy/asio/io_context.hpp>
#include <lcy/asio/work_guard.hpp>

#include "mindstack/core/log/log.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/util/thread_name.hpp"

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
    thread_pool() : work_guard_(ioc_), thread_num_(1) {}

    void set_thread_num(std::size_t thread_num)
    {
        thread_num_ = thread_num;
    }

    void post(task_type task)
    {
        if ( task ) {
            lcy::asio::post(ioc_, [task](){
                try {
                    task();
                } catch ( const std::exception& e ) {
                    MINDSTACK_LOG_ERROR("root")
                        << "worker task threw exception : " << e.what();
                } catch ( ... ) {
                    MINDSTACK_LOG_ERROR("root")
                        << "worker task threw unknown exception";
                }
            });
        }
    }

    void start()
    {
        for ( std::size_t i = 0; i < thread_num_; ++i ) {
            threads_.push_back(std::thread([this](){
                ::mindstack::core::util::set_thread_name("worker");
                ioc_.run();
            }));
        }
    }

    void stop()
    {
        lcy::asio::post(ioc_, [this](){
            work_guard_.reset();
        });

        for ( auto iter = threads_.begin();
                iter != threads_.end(); ++iter ) {
            if ( iter->joinable() ) {
                iter->join();
            }
        }
    }

private:
    lcy::asio::io_context ioc_;
    lcy::asio::work_guard work_guard_;

    std::size_t thread_num_;
    std::list<std::thread> threads_;
};

}   // namespace detail
}   // namespace worker
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_DETAIL_THREAD_POOL_HPP_
