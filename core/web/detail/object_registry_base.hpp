#ifndef __MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_BASE_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_BASE_HPP__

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
    object_id get_id() const override
    {
        return object_id(&id_);
    }

    static object_id id()
    {
        return object_id(&id_);
    }

private:
    static int id_;
};

template <typename Object>
int object_registry_base<Object>::id_ = 0;

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_BASE_HPP__
