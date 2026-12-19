#ifndef _MINDSTACK_CORE_UTIL_THREAD_NAME_HPP_
#define _MINDSTACK_CORE_UTIL_THREAD_NAME_HPP_

#include <string>
#include <sys/prctl.h>

namespace mindstack
{
namespace core
{
namespace util
{

inline void set_thread_name(const std::string& name)
{
    ::prctl(PR_SET_NAME, name.c_str(), 0, 0, 0);
}

}   // namespace util
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTIL_THREAD_NAME_HPP_
