#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_

#include <memory>
#include <string>
#include <utility>
#include <cstddef>

#include <mysql.h>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/mysql/detail/result.hpp"
#include "mindstack/core/db/mysql/detail/statement.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace mysql
{
namespace detail
{

class connection_config
{
public:
    connection_config() :
        enable(false),
        host("127.0.0.1"),
        port(3306),
        user(),
        password(),
        database(),
        charset("utf8mb4"),
        unix_socket(),
        connect_timeout(5),
        pool_size(4) {}

public:
    bool enable;
    std::string host;
    unsigned int port;
    std::string user;
    std::string password;
    std::string database;
    std::string charset;
    std::string unix_socket;
    unsigned int connect_timeout;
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

    statement::sptr_type prepare(std::string sql);

    void query(const std::string& sql, result& out);
    void execute(const std::string& sql);

    void begin_transaction();
    void commit();
    void rollback();

    unsigned long long get_affected_rows() const;
    unsigned long long get_insert_id() const;

    MYSQL* get_native_handle() const;

private:
    void check_connected(const std::string& context) const;
    void check_error(const std::string& context) const;

private:
    MYSQL* handle_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/db/mysql/detail/impl/connection.ipp"

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_
