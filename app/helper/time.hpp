#ifndef __MINDSTACK_APP_HELPER_TIME_HPP__
#define __MINDSTACK_APP_HELPER_TIME_HPP__

#include <chrono>
#include <ctime>
#include <string>

#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_HELPER(time_helper)
{
public:
    typedef std::chrono::steady_clock::time_point steady_time_type;

public:
    std::time_t system_now() const
    {
        return std::time(0);
    }

    steady_time_type steady_now() const
    {
        return std::chrono::steady_clock::now();
    }

    std::string strf_now(const std::string& format = "%Y-%m-%d %H:%M:%S") const
    {
        std::time_t value = system_now();
        std::tm broken_down;

        if ( ::localtime_r(&value, &broken_down) == 0 ) {
            return std::string();
        }

        char buffer[128];

        if ( std::strftime(buffer, sizeof(buffer), format.c_str(),
                &broken_down) == 0 ) {
            return std::string();
        }

        return buffer;
    }
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_HELPER_TIME_HPP__
