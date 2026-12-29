#ifndef _MINDSTACK_CORE_WORKER_WORKER_HPP_
#define _MINDSTACK_CORE_WORKER_WORKER_HPP_

#include "mindstack/core/worker/detail/manager.hpp"

#define MINDSTACK_WORKER_POST(...) \
    (::mindstack::worker::detail::manager::instance().post(__VA_ARGS__))

#endif  // _MINDSTACK_CORE_WORKER_WORKER_HPP_
