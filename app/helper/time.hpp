#ifndef __MINDSTACK_APP_HELPER_TIME_HPP__
#define __MINDSTACK_APP_HELPER_TIME_HPP__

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
    std::string now(const std::string& format = "%Y-%m-%d %H:%M:%S") const
    {
        std::time_t value = std::time(0);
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
