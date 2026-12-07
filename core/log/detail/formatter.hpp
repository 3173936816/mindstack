#ifndef __MINDSTACK_CORE_LOG_DETAIL_FORMATTER_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_FORMATTER_HPP__

#include <list>
#include <memory>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/event.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class formatter :
    private noncopyable
{
public:
    typedef std::shared_ptr<formatter> sptr_type;

public:
    class item_base
    {
    public:
        typedef std::shared_ptr<item_base> sptr_type;

    public:
        virtual ~item_base() {}
        virtual void format(event::sptr_type esptr, std::ostringstream& oss) = 0;
    };

    static const char* default_pattern()
    {
        return "[%d{%Y-%m-%d %H:%M:%S}]%T[%l]%T[pid:%p]%T[tid:%t]%T[%f:%n]%T[%c]%T%m%E";
    }

public:
    formatter(std::string pattern = default_pattern()) :
        pattern_(std::move(pattern))
    {
        parse_pattern();
    }

    const std::string& get_pattern() const
    {
        return pattern_;
    }

    std::string format(event::sptr_type esptr)
    {
        std::ostringstream oss;
        for ( auto item : items_ ) {
            item->format(esptr, oss);
        } 

        return oss.str();
    }

private:
   /*
    *    %l	level
    *    %p	pid
    *    %t	thread_id
    *    %d	timestamp
    *    %f	file_name
    *    %n	file_line
    *    %c	logger_name
    *    %m	message
    *    %T	tab
    *    %E	enter
    *    %%	literal
    * 
    * "[%d{%Y-%m-%d %H:%M:%S}]%T[%l]%T[pid:%p]%T[tid:%t]%T[%f:%n]%T[%c]%T%m%E"
    */
    inline void parse_pattern();

private:
    std::string pattern_;
    std::list<item_base::sptr_type> items_;
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/log/detail/impl/formatter.ipp"

#endif  // __MINDSTACK_CORE_LOG_DETAIL_FORMATTER_HPP__