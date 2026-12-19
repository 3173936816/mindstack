#ifndef _MINDSTACK_CORE_NETWORK_NETWORK_HPP_
#define _MINDSTACK_CORE_NETWORK_NETWORK_HPP_

#include "mindstack/core/network/detail/network_server.hpp"

namespace mindstack
{
namespace core
{
namespace network
{

/*****************************************************************
 * network
 *****************************************************************/

#define MINDSTACK_NETWORK_SERVER() \
    (::mindstack::core::network::detail::fetch_network_server())

}   // namespace network
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NETWORK_NETWORK_HPP_
