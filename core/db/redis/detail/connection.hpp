#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_CONNECTION_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_CONNECTION_HPP_

#include <list>
#include <memory>
#include <string>
#include <utility>
#include <cstddef>

#include <hiredis.h>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/redis/detail/value.hpp"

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

class connection_config
{
public:
    connection_config() :
        enable(false),
        host("127.0.0.1"),
        port(6379),
        username(),
        password(),
        database(0),
        connect_timeout(5),
        timeout(5),
        pool_size(4) {}

public:
    bool enable;
    std::string host;
    unsigned int port;
    std::string username;
    std::string password;
    unsigned int database;
    unsigned int connect_timeout;
    unsigned int timeout;
    std::size_t pool_size;
};

class connection :
    private noncopyable
{
public:
    typedef std::shared_ptr<connection> sptr_type;

public:
    connection();
    ~connection();

    void connect(const connection_config& config);
    void close();
    bool is_connected() const;

    void command(const std::list<std::string>& args, value& out);

    redisContext* get_native_handle() const;

private:
    void fill_value_from_reply(const redisReply* reply, value& out) const;
    void check_connected(const std::string& context) const;
    void check_error(const std::string& context) const;

private:
    redisContext* context_;
};

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/db/redis/detail/impl/connection.ipp"

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_CONNECTION_HPP_
