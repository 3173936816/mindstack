#ifndef __MINDSTACK_CORE_WEB_SERVICE_BASE_HPP__
#define __MINDSTACK_CORE_WEB_SERVICE_BASE_HPP__

#include <memory>

#include "mindstack/core/web/detail/object_registry_base.hpp"

namespace mindstack
{
namespace core
{
namespace web
{

template <typename SubService>
class service_base :
    public detail::object_registry_base<
        service_base<
            SubService
        >
    >
{
public:
    typedef std::shared_ptr<service_base> sptr_type;

public:
    virtual ~service_base() {}
};

}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_SERVICE_BASE_HPP__