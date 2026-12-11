#ifndef __MINDSTACK_APP_HELPER_INTERFACE_HPP__
#define __MINDSTACK_APP_HELPER_INTERFACE_HPP__

#include "mindstack/app/helper/formatter.hpp"

namespace mindstack
{
namespace app
{

inline void load_app_helper()
{
    MINDSTACK_WEB_REGISTER_HELPER(formatter);
}

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_HELPER_INTERFACE_HPP__
