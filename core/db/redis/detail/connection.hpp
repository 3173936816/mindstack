#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_CONNECTION_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_CONNECTION_HPP_

#include <string>
#include <vector>
#include <cstdarg>
#include <cstring>
#include <cstddef>
#include <stdexcept>

#include <hiredis/hiredis.h>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/redis/detail/config.hpp"
#include "mindstack/core/db/redis/detail/reply.hpp"

namespace mindstack
{
namespace db
{
namespace redis
{
namespace detail
{

class connection :
    private noncopyable
{
public:
    explicit connection(const config& cfg) :
        ctx_(0)
    {
        connect(cfg);
    }

    ~connection()
    {
        close();
    }

    bool is_valid() const
    {
        if ( ctx_ == 0 || ctx_->err != 0 ) {
            return false;
        }

        try {
            reply r = command("PING");
            return !r.is_error() && r.get_string() == "PONG";
        } catch ( ... ) {
            return false;
        }
    }

    bool reset()
    {
        return ctx_ != 0 && ctx_->err == 0;
    }

    void close()
    {
        if ( ctx_ == 0 ) {
            return;
        }

        redisFree(ctx_);
        ctx_ = 0;
    }

    reply command(const char* format, ...) const
    {
        ensure_open();

        va_list ap;
        va_start(ap, format);
        redisReply* native_reply = static_cast<redisReply*>(
            redisvCommand(ctx_, format, ap));
        va_end(ap);

        if ( native_reply == 0 ) {
            throw_error("redis command failed");
        }

        return reply(native_reply);
    }

    reply command(const std::vector<std::string>& args) const
    {
        ensure_open();

        if ( args.empty() ) {
            throw std::runtime_error("redis command : args is empty");
        }

        std::vector<const char*> argv(args.size());
        std::vector<std::size_t> argvlen(args.size());

        for ( std::size_t i = 0; i < args.size(); ++i ) {
            argv[i] = args[i].data();
            argvlen[i] = args[i].size();
        }

        redisReply* native_reply = static_cast<redisReply*>(
            redisCommandArgv(ctx_, static_cast<int>(args.size()),
                &argv[0], &argvlen[0]));

        if ( native_reply == 0 ) {
            throw_error("redis command failed");
        }

        return reply(native_reply);
    }

    redisContext* native_handle() const
    {
        return ctx_;
    }

private:
    void connect(const config& cfg)
    {
        redisOptions options;
        std::memset(&options, 0, sizeof(options));
        options.type = REDIS_CONN_TCP;
        options.endpoint.tcp.ip = cfg.host_.c_str();
        options.endpoint.tcp.port = static_cast<int>(cfg.port_);

        struct timeval connect_timeout;
        connect_timeout.tv_sec = static_cast<time_t>(cfg.connect_timeout_);
        connect_timeout.tv_usec = 0;
        options.connect_timeout = &connect_timeout;

        struct timeval command_timeout;
        command_timeout.tv_sec = static_cast<time_t>(cfg.timeout_);
        command_timeout.tv_usec = 0;
        options.command_timeout = &command_timeout;

        ctx_ = redisConnectWithOptions(&options);

        if ( ctx_ == 0 ) {
            throw std::runtime_error(
                "redis connection failed : out of memory");
        }

        if ( ctx_->err != 0 ) {
            std::string message = ctx_->errstr;
            close();
            throw std::runtime_error(
                "redis connection failed : " + message);
        }

        try {
            authenticate(cfg);
            select_database(cfg);
        } catch ( ... ) {
            close();
            throw;
        }
    }

    void authenticate(const config& cfg) const
    {
        if ( cfg.password_.empty() ) {
            return;
        }

        std::vector<std::string> args;
        args.push_back("AUTH");

        if ( !cfg.username_.empty() ) {
            args.push_back(cfg.username_);
        }

        args.push_back(cfg.password_);

        reply r = command(args);

        if ( r.is_error() ) {
            throw std::runtime_error(
                "redis auth failed : " + r.get_string());
        }
    }

    void select_database(const config& cfg) const
    {
        if ( cfg.database_ == 0 ) {
            return;
        }

        std::vector<std::string> args;
        args.push_back("SELECT");
        args.push_back(std::to_string(cfg.database_));

        reply r = command(args);

        if ( r.is_error() ) {
            throw std::runtime_error(
                "redis select database failed : " + r.get_string());
        }
    }

    void ensure_open() const
    {
        if ( ctx_ == 0 ) {
            throw std::runtime_error("redis connection is closed");
        }

        if ( ctx_->err != 0 ) {
            throw_error("redis connection error");
        }
    }

    void throw_error(const std::string& context) const
    {
        std::string message = context;

        if ( ctx_ != 0 && ctx_->errstr[0] != '\0' ) {
            message += " : ";
            message += ctx_->errstr;
        }

        throw std::runtime_error(message);
    }

private:
    redisContext* ctx_;
};

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_CONNECTION_HPP_
