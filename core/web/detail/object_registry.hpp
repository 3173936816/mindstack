#ifndef _MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_HPP_

#include <memory>
#include <cstddef>
#include <utility>
#include <unordered_map>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

class object_base :
    private noncopyable
{
public:
    typedef std::size_t id_type;
    typedef std::shared_ptr<object_base> sptr_type;

public:
    virtual ~object_base() {}
    virtual id_type get_id() const = 0;
};

template <typename T>
class object_registry :
    public object_base
{
public:
    typedef std::shared_ptr<T> sptr_type;

public:
    static id_type id()
    {
        static int tag = 0;
        return reinterpret_cast<id_type>(&tag);
    }

    id_type get_id() const override
    {
        return id();
    }
};

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_OBJECT_REGISTRY_HPP_
