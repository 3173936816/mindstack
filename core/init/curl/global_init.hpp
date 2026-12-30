#ifndef _MINDSTACK_CORE_INIT_CURL_GLOBAL_INIT_HPP_
#define _MINDSTACK_CORE_INIT_CURL_GLOBAL_INIT_HPP_

#include <curl/curl.h>

namespace mindstack
{
namespace init
{
namespace curl
{

inline void global_init()
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

inline void global_uninit()
{
    curl_global_cleanup();
}

}   // namespace curl
}   // namespace init
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_INIT_CURL_GLOBAL_INIT_HPP_
