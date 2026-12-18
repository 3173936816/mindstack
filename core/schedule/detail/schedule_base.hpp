#ifndef _MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULE_BASE_HPP_
#define _MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULE_BASE_HPP_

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

#endif  // _MINDSTACK_CORE_SCHEDULE_DETAIL_SCHEDULE_BASE_HPP_
