#ifndef __MINDSTACK_CORE_WEB_CONTROLLER_HPP__
#define __MINDSTACK_CORE_WEB_CONTROLLER_HPP__

#include <memory>

#include "mindstack/core/web/detail/object_registry_base.hpp"

namespace mindstack
{
namespace core
{
namespace web
{

template <typename SubController>
class controller :
    public detail::object_registry_base<controller>
{
public:
    typedef std::shared_ptr<controller> sptr_type;

public:
    virtual ~controller() {}
};

}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_CONTROLLER_HPP__