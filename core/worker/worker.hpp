#ifndef _MINDSTACK_CORE_WORKER_WORKER_HPP_
#define _MINDSTACK_CORE_WORKER_WORKER_HPP_

#include "mindstack/core/worker/detail/manager.hpp"

#define MINDSTACK_WORKER_POST(task) \
    (::mindstack::worker::detail::manager::instance().post(task))

#endif  // _MINDSTACK_CORE_WORKER_WORKER_HPP_
