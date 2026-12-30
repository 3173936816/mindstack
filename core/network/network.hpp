#ifndef _MINDSTACK_CORE_NETWORK_NETWORK_HPP_
#define _MINDSTACK_CORE_NETWORK_NETWORK_HPP_

#include "mindstack/core/network/detail/manager.hpp"
#include "mindstack/core/network/detail/http_client.hpp"

#define MINDSTACK_NETWORK_SERVER() \
    (::mindstack::network::detail::manager::instance())

#define MINDSTACK_NETWORK_CREATE_CLIENT(base_url) \
    (::mindstack::network::detail::create_http_client(base_url))

#endif  // _MINDSTACK_CORE_NETWORK_NETWORK_HPP_
