#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_REPLY_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_REPLY_HPP_

#include <string>
#include <cstddef>
#include <stdexcept>

#include <hiredis/hiredis.h>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace db
{
namespace redis
{
namespace detail
{

class reply :
    private noncopyable
{
public:
    reply() :
        reply_(0) {}

    explicit reply(redisReply* native_reply) :
        reply_(native_reply) {}

    reply(reply&& other) noexcept :
        reply_(other.reply_)
    {
        other.reply_ = 0;
    }

    reply& operator=(reply&& other) noexcept
    {
        if ( this != &other ) {
            reset();
            reply_ = other.reply_;
            other.reply_ = 0;
        }

        return *this;
    }

    ~reply()
    {
        reset();
    }

    void reset()
    {
        if ( reply_ ) {
            freeReplyObject(reply_);
            reply_ = 0;
        }
    }

    redisReply* release()
    {
        redisReply* native_reply = reply_;
        reply_ = 0;
        return native_reply;
    }

    bool valid() const
    {
        return reply_ != 0;
    }

    bool is_error() const
    {
        return reply_ != 0 && reply_->type == REDIS_REPLY_ERROR;
    }

    bool is_nil() const
    {
        return reply_ == 0 || reply_->type == REDIS_REPLY_NIL;
    }

    bool is_string() const
    {
        return reply_ != 0
            && ( reply_->type == REDIS_REPLY_STRING
                || reply_->type == REDIS_REPLY_STATUS
                || reply_->type == REDIS_REPLY_ERROR );
    }

    bool is_integer() const
    {
        return reply_ != 0 && reply_->type == REDIS_REPLY_INTEGER;
    }

    bool is_array() const
    {
        return reply_ != 0 && reply_->type == REDIS_REPLY_ARRAY;
    }

    std::string get_string() const
    {
        if ( !reply_ || reply_->type == REDIS_REPLY_NIL ) {
            return std::string();
        }

        if ( !is_string() ) {
            throw std::runtime_error("redis reply : not a string");
        }

        if ( reply_->str == 0 ) {
            return std::string();
        }

        return std::string(reply_->str, reply_->len);
    }

    long long get_int() const
    {
        if ( !is_integer() ) {
            throw std::runtime_error("redis reply : not an integer");
        }

        return reply_->integer;
    }

    std::size_t size() const
    {
        if ( !is_array() ) {
            return 0;
        }

        return reply_->elements;
    }

    redisReply* get_element(std::size_t index) const
    {
        if ( !is_array() || index >= reply_->elements ) {
            return 0;
        }

        return reply_->element[index];
    }

    redisReply* native_handle() const
    {
        return reply_;
    }

private:
    redisReply* reply_;
};

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_REPLY_HPP_
