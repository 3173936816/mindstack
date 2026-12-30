#ifndef _MINDSTACK_CORE_INIT_INIT_HPP_
#define _MINDSTACK_CORE_INIT_INIT_HPP_

#include "mindstack/core/web/web.hpp"
#include "mindstack/core/init/curl/global_init.hpp"
#include "mindstack/core/init/web/middleware/access.hpp"
#include "mindstack/core/init/web/middleware/server_message.hpp"
#include "mindstack/core/init/web/middleware/cors.hpp"

namespace mindstack
{
namespace init
{

inline void init()
{
    curl::global_init();
}

inline void uninit()
{
    curl::global_uninit();
}

}   // namespace init
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_INIT_HPP_
