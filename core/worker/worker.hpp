#ifndef _MINDSTACK_CORE_WORKER_WORKER_HPP_
#define _MINDSTACK_CORE_WORKER_WORKER_HPP_

#include "mindstack/core/worker/detail/workers.hpp"

namespace mindstack
{
namespace core
{
namespace worker
{

/*****************************************************************
 * workers
 *****************************************************************/

#define MINDSTACK_WROKER_WORKERS() \
    (::mindstack::core::worker::detail::fetch_workers())

}   // namespace worker
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WORKER_WORKER_HPP_
