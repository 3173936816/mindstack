#ifndef __MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULE_BASE_HPP__
#define __MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULE_BASE_HPP__

namespace mindstack
{
namespace core
{
namespace schedule
{
namespace detail
{

class schedule_base
{
public:
    virtual ~schedule_base() {}
    virtual void operator()() = 0;
};

}   // namespace detail
}   // namespace schedule
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULE_BASE_HPP__
