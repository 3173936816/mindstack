#ifndef _MINDSTACK_CORE_WORKER_WORKER_HPP_
#define _MINDSTACK_CORE_WORKER_WORKER_HPP_

#include "mindstack/core/worker/detail/workers.hpp"

namespace mindstack
{
namespace worker
{

/*****************************************************************
 * workers
 *****************************************************************/

#define MINDSTACK_WORKER_WORKERS() \
    (::mindstack::worker::detail::fetch_workers())

}   // namespace worker
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_WORKER_HPP_
