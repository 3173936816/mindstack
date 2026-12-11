#ifndef __MINDSTACK_CORE_WEB_DETAIL_OBJECT_BASE_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_OBJECT_BASE_HPP__

#include <cstddef>
#include <functional>
#include <memory>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class object_base :
    private noncopyable
{
public:
    typedef std::shared_ptr<object_base> sptr_type;

public:
    class object_id
    {
    public:
        explicit object_id(void* id) : id_(id) {}

        operator void*() const
        {
            return id_;
        }

    private:
        void* id_;
    };

public:
    virtual ~object_base() {}
    virtual object_id get_id() const = 0;
};

struct object_id_hash
{
    std::size_t operator()(const object_base::object_id& id) const
    {
        return std::hash<void*>()(static_cast<void*>(id));
    }
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_OBJECT_BASE_HPP__
