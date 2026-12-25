#ifndef _MINDSTACK_CORE_NONCOPYABLE_HPP_
#define _MINDSTACK_CORE_NONCOPYABLE_HPP_

namespace mindstack
{
namespace core
{

class noncopyable
{
protected:
    noncopyable() {}
    ~noncopyable() {}

private:
    noncopyable(const noncopyable&);
    noncopyable& operator=(const noncopyable&);
};

}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NONCOPYABLE_HPP_
