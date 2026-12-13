#ifndef __MINDSTACK_CORE_WEB_DETAIL_COMPONENT_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_COMPONENT_HPP__

#include <memory>
#include <cstddef>
#include <functional>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/object_registry_base.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class middleware_base :
    private noncopyable
{
public:
    typedef std::shared_ptr<middleware_base> sptr_type;
    typedef std::function<void()> next_func_type;

public:
    virtual ~middleware_base() {}
    virtual void handle(context& ctx, next_func_type next) = 0;
};

class schedule_base
{
public:
    virtual ~schedule_base() {}
    virtual void operator()() = 0;
};

template <typename Service>
using service_base = object_registry_base<Service>;

template <typename Helper>
using helper_base = object_registry_base<Helper>;

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_COMPONENT_HPP__
