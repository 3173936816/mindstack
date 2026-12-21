#ifndef _MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_BASE_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_BASE_HPP_

#include <memory>

#include "mindstack/core/web/detail/object_base.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

template <typename Object>
class object_registry_base :
    public object_base
{
public:
    typedef Object object_type;
    typedef std::shared_ptr<object_type> sptr_type;

public:
    static object_id id()
    {
        static int id = 0;
        return object_id(&id);
    }

    object_id get_id() const override
    {
        return id();
    }
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_BASE_HPP_
