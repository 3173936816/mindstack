#ifndef _MINDSTACK_CORE_LOG_DETAIL_RECORD_HPP_
#define _MINDSTACK_CORE_LOG_DETAIL_RECORD_HPP_

#include <string>
#include <memory>
#include <osstream> 

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/level.hpp"

namespace mindstack
{
namespace log
{
namespace detail
{

struct record :
    private noncopyable
{
    typedef std::shared_ptr<record> sptr_type;

    level level_;
    long long pid_;
    long long tid_;
    std::string file_name_;
    std::size_t file_line_;
    std::time_t timestamp_;
    std::string logger_name_;
    std::ostringstream oss_context_;
};

}   // namespace detail
}   // namespace log
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_LOG_DETAIL_RECORD_HPP_