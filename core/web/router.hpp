#ifndef __MINDSTACK_CORE_WEB_ROUTER_HPP__
#define __MINDSTACK_CORE_WEB_ROUTER_HPP__

#include <cstddef>
#include <functional>
#include <list>
#include <memory>
#include <unordered_map>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/web/types.hpp"
#include "mindstack/core/web/component.hpp"

namespace mindstack
{
namespace core
{
namespace web
{

class router :
    private noncopyable
{
public:
    typedef std::shared_ptr<router> sptr_type;

    typedef std::function<
        void (
            context& ctx
        )
    > func_type;

private:

    struct route_entry
    {
        typedef std::shared_ptr<route_entry> sptr_type;

        func_type func_;
        method_type method_;
        std::string path_pattern_;
        std::list<middleware_base::sptr_type> mws_;
    };

private:
    std::unordered_map<
        method_type,
        std::unordered_map<
            std::string,
            route_entry::sptr_type
        >
    > routes_;
};

}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_ROUTER_HPP__
