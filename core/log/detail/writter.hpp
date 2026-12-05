#ifndef __MINDSTACK_CORE_LOG_DETAIL_WRITTER_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_WRITTER_HPP__

#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <utility>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/log/detail/dispatcher.hpp"
#include "mindstack/core/log/detail/event.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class writter :
    private noncopyable
{
public:
    writter(std::string logger_name, level lv,
        const char* file, std::size_t file_line)
    {
        lsptr_ = fetch_dispatcher().get_logger(logger_name);

        if ( lsptr_ && lsptr_->should_log(lv) ) {
            esptr_ = std::make_shared<event>(lv, file, file_line, std::move(logger_name));
        }
    }

    ~writter()
    {
        if ( lsptr_ && esptr_ ) {
            fetch_dispatcher().log(lsptr_, esptr_);
        }
    }

    template <typename T>
    writter& operator<<(const T& value)
    {
        if ( esptr_ ) {
            esptr_->get_oss() << value;
        }
        return *this;
    }

private:
    event::sptr_type esptr_;
    logger::sptr_type lsptr_;
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_WRITTER_HPP__
