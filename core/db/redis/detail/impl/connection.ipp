#include <list>
#include <memory>
#include <string>
#include <vector>
#include <cstddef>
#include <utility>
#include <sys/time.h>

#include <hiredis.h>

#include "mindstack/core/db/redis/detail/error.hpp"
#include "mindstack/core/db/redis/detail/value.hpp"
#include "mindstack/core/db/redis/detail/connection.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace redis
{
namespace detail
{

struct redis_reply_free
{
    void operator()(redisReply* reply) const
    {
        if ( reply != 0 ) {
            freeReplyObject(reply);
        }
    }
};

inline const char* redis_error_message(const redisContext* context)
{
    if ( context == 0 ) {
        return "connection is null";
    }

    if ( context->errstr[0] != '\0' ) {
        return context->errstr;
    }

    return "unknown error";
}

inline void connection::fill_value_from_reply(const redisReply* reply,
    value& out) const
{
    if ( reply == 0 ) {
        out.set_null();
        return;
    }

    switch ( reply->type ) {
        case REDIS_REPLY_NIL : {
            out.set_null();
            break;
        }
        case REDIS_REPLY_STRING :
        case REDIS_REPLY_VERB :
        case REDIS_REPLY_BIGNUM : {
            std::string data = reply->str
                ? std::string(reply->str, reply->len) : std::string();
            out.set_string(std::move(data));
            break;
        }
        case REDIS_REPLY_STATUS : {
            std::string data = reply->str
                ? std::string(reply->str, reply->len) : std::string();
            out.set_status(std::move(data));
            break;
        }
        case REDIS_REPLY_ERROR : {
            std::string data = reply->str
                ? std::string(reply->str, reply->len)
                : std::string("redis error");
            throw db_error("db::redis::value : redis error reply : " + data);
        }
        case REDIS_REPLY_INTEGER : {
            out.set_integer(reply->integer);
            break;
        }
        case REDIS_REPLY_DOUBLE : {
            out.set_real(reply->dval);
            break;
        }
        case REDIS_REPLY_BOOL : {
            out.set_boolean(reply->integer != 0);
            break;
        }
        case REDIS_REPLY_ARRAY :
        case REDIS_REPLY_MAP :
        case REDIS_REPLY_SET :
        case REDIS_REPLY_PUSH : {
            value::elements_type elements;

            for ( std::size_t i = 0; i < reply->elements; ++i ) {
                value element;
                fill_value_from_reply(reply->element[i], element);
                elements.push_back(std::move(element));
            }

            out.set_array(std::move(elements));
            break;
        }
        default : {
            if ( reply->str != 0 ) {
                out.set_string(std::string(reply->str, reply->len));
                break;
            }

            if ( reply->elements > 0 && reply->element != 0 ) {
                value::elements_type elements;

                for ( std::size_t i = 0; i < reply->elements; ++i ) {
                    value element;
                    fill_value_from_reply(reply->element[i], element);
                    elements.push_back(std::move(element));
                }

                out.set_array(std::move(elements));
                break;
            }

            out.set_null();
            break;
        }
    }
}

inline connection::connection() :
    context_(0) {}

inline connection::~connection()
{
    close();
}

inline void connection::connect(const connection_config& config)
{
    close();

    struct timeval connect_tv;
    connect_tv.tv_sec = static_cast<time_t>(config.connect_timeout);
    connect_tv.tv_usec = 0;

    redisContext* context = redisConnectWithTimeout(
        config.host.c_str(), static_cast<int>(config.port), connect_tv);

    std::string context_text = "db::redis::connection::connect : ";
    context_text += config.host;
    context_text += ":";
    context_text += std::to_string(config.port);

    if ( context == 0 ) {
        throw db_error(context_text + " : redisConnectWithTimeout failed");
    }

    if ( context->err != 0 ) {
        int code = context->err;
        const char* message = redis_error_message(context);
        std::string message_text = message;

        redisFree(context);
        throw_db_error(std::move(context_text),
            code, message_text.c_str());
    }

    if ( config.timeout > 0 ) {
        struct timeval command_tv;
        command_tv.tv_sec = static_cast<time_t>(config.timeout);
        command_tv.tv_usec = 0;

        if ( redisSetTimeout(context, command_tv) != REDIS_OK ) {
            int code = context->err;
            const char* message = redis_error_message(context);
            std::string message_text = message;

            redisFree(context);
            throw_db_error(std::move(context_text),
                code, message_text.c_str());
        }
    }

    context_ = context;

    try {
        if ( !config.password.empty() ) {
            value reply;

            if ( config.username.empty() ) {
                command({"AUTH", config.password}, reply);
            } else {
                command({"AUTH", config.username, config.password}, reply);
            }
        }

        if ( config.database != 0 ) {
            value reply;
            command({"SELECT", std::to_string(config.database)}, reply);
        }
    } catch ( ... ) {
        close();
        throw;
    }
}

inline void connection::close()
{
    if ( context_ != 0 ) {
        redisFree(context_);
        context_ = 0;
    }
}

inline bool connection::is_connected() const
{
    return context_ != 0 && context_->err == 0;
}

inline void connection::command(const std::list<std::string>& args,
    value& out)
{
    check_connected("db::redis::connection::command");

    if ( args.empty() ) {
        throw db_error("db::redis::connection::command : empty command");
    }

    std::vector<const char*> argv(args.size());
    std::vector<std::size_t> argvlen(args.size());

    std::size_t index = 0;

    for ( auto iter = args.begin(); iter != args.end(); ++iter, ++index ) {
        argv[index] = iter->data();
        argvlen[index] = iter->size();
    }

    void* raw_reply = redisCommandArgv(context_,
        static_cast<int>(argv.size()), &argv[0], &argvlen[0]);

    if ( raw_reply == 0 ) {
        check_error("db::redis::connection::command : " + args.front());
    }

    std::unique_ptr<redisReply, redis_reply_free> reply(
        static_cast<redisReply*>(raw_reply));

    if ( reply->type == REDIS_REPLY_ERROR ) {
        std::string message = reply->str
            ? std::string(reply->str, reply->len)
            : std::string("redis error");

        throw db_error(
            "db::redis::connection::command : " + args.front()
            + " failed : " + message);
    }

    fill_value_from_reply(reply.get(), out);
}

inline redisContext* connection::get_native_handle() const
{
    return context_;
}

inline void connection::check_connected(const std::string& context) const
{
    if ( context_ == 0 ) {
        throw db_error(context + " : connection is not connected");
    }

    if ( context_->err != 0 ) {
        throw_db_error(context, context_->err,
            redis_error_message(context_));
    }
}

inline void connection::check_error(const std::string& context) const
{
    if ( context_ == 0 ) {
        throw db_error(context + " : connection is not connected");
    }

    throw_db_error(context, context_->err,
        redis_error_message(context_));
}

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace core
}   // namespace mindstack
