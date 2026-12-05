#ifndef __MINDSTACK_CORE_LOG_DETAIL_EVENT_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_EVENT_HPP__

#include <ctime>
#include <memory>
#include <sstream>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/level.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class event :
    private noncopyable
{
public:
    typedef std::shared_ptr<event> sptr_type;

public:
    event(level l, std::string file_name,
        std::size_t file_line,
        std::string logger_name) :
        pid_(::getpid()),
        level_(l),
        thread_id_(::syscall(SYS_gettid)),
        timestamp_(std::time(0)),
        file_name_(std::move(file_name)),
        file_line_(file_line),
        logger_name_(std::move(logger_name)) {}

    pid_t get_pid() const
    {
        return pid_;
    }

    level get_level() const
    {
        return level_;
    }

    long get_thread_id() const
    {
        return thread_id_;
    }

    std::time_t get_timestamp() const
    {
        return timestamp_;
    }

    const std::string& get_file_name() const
    {
        return file_name_;
    }

    std::size_t get_file_line() const
    {
        return file_line_;
    }

    const std::string& get_logger_name() const
    {
        return logger_name_;
    }

    std::string get_message() const
    {
        return oss_.str();
    }

    std::ostringstream& get_oss()
    {
        return oss_;
    }

private:
    pid_t pid_;
    level level_;
    long thread_id_;
    std::time_t timestamp_;
    std::string file_name_;
    std::size_t file_line_;
    std::string logger_name_;
    std::ostringstream oss_;
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_EVENT_HPP__