#ifndef __MINDSTACK_CORE_WEB_DETAIL_OBJECT_REPOSITORY_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_OBJECT_REPOSITORY_HPP__

#include <memory>
#include <unordered_map>
#include <utility>

#include "mindstack/core/web/detail/object_base.hpp"
#include "mindstack/core/web/detail/object_registry_base.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class object_repository
{
private:
    typedef object_base::object_id object_id_type;
    typedef object_base::sptr_type object_sptr_type;

    typedef std::unordered_map<
        object_id_type,
        object_sptr_type,
        object_id_hash
    > object_map_type;

public:
    template <typename Object>
    void add(std::shared_ptr<Object> object)
    {
        if ( object ) {
            objects_[object->get_id()] = std::move(object);
        }
    }

    template <typename Object>
    std::shared_ptr<Object> get() const
    {
        const object_id_type id = object_registry_base<Object>::id();
        const object_map_type::const_iterator iter = objects_.find(id);

        if ( iter == objects_.end() ) {
            return 0;
        }

        return std::static_pointer_cast<Object>(iter->second);
    }

private:
    object_map_type objects_;
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_OBJECT_REPOSITORY_HPP__
