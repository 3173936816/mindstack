#ifndef __MINDSTACK_CORE_NONCOPYABLE_HPP__
#define __MINDSTACK_CORE_NONCOPYABLE_HPP__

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

#endif  // __MINDSTACK_CORE_NONCOPYABLE_HPP__
