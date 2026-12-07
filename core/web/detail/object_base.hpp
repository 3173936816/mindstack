#ifndef __MINDSTACK_CORE_WEB_DETAIL_OBJECT_BASE_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_OBJECT_BASE_HPP__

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
		object_id(void* id) : id_(id) {}
		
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

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_OBJECT_BASE_HPP__