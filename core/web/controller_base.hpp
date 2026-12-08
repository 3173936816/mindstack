#ifndef __MINDSTACK_CORE_WEB_CONTROLLER_BASE_HPP__
#define __MINDSTACK_CORE_WEB_CONTROLLER_BASE_HPP__

#include <memory>

#include "mindstack/core/web/detail/object_registry_base.hpp"

namespace mindstack
{
namespace core
{
namespace web
{

template <typename SubController>
class controller_base :
    public detail::object_registry_base<
        controller_base<
            SubController
        >
    >
{
public:
    typedef std::shared_ptr<controller_base> sptr_type;

public:
    virtual ~controller_base() {}
};

}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_CONTROLLER_BASE_HPP__