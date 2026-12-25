#ifndef _MINDSTACK_CORE_NONCOPYABLE_HPP_
#define _MINDSTACK_CORE_NONCOPYABLE_HPP_

namespace mindstack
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

}   // namespace mindstack

#endif  // _MINDSTACK_CORE_NONCOPYABLE_HPP_
