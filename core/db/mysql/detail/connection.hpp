#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_

#include <string>
#include <memory>
#include <stdexcept>

#include <mysql.h>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/db/mysql/detail/config.hpp"
#include "mindstack/core/db/mysql/detail/stmt.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
{
namespace detail
{

class connection :
    public std::enable_shared_from_this<connection>,
    private noncopyable
{
public:
    explicit connection(const config& cfg) :
        native_(0),
        database_(cfg.database_)
    {
        native_ = ::mysql_init(0);

        if ( native_ == 0 ) {
            throw std::runtime_error(
                "mysql connection failed : mysql_init failed");
        }

        unsigned int connect_timeout =
            static_cast<unsigned int>(cfg.connect_timeout_);

        if ( ::mysql_options(native_, MYSQL_OPT_CONNECT_TIMEOUT,
                &connect_timeout) != 0 ) {
            fail("mysql_options connect timeout failed");
        }

        if ( !cfg.charset_.empty()
                && ::mysql_options(native_, MYSQL_SET_CHARSET_NAME,
                    cfg.charset_.c_str()) != 0 ) {
            fail("mysql_options charset failed");
        }

        MYSQL* connected = ::mysql_real_connect(native_,
            cfg.host_.c_str(),
            cfg.user_.c_str(),
            cfg.password_.c_str(),
            cfg.database_.empty() ? 0 : cfg.database_.c_str(),
            static_cast<unsigned int>(cfg.port_),
            0,
            0);

        if ( connected == 0 ) {
            fail("mysql connection failed");
        }
    }

    ~connection()
    {
        close();
    }

    bool is_valid() const
    {
        if ( native_ == 0 ) {
            return false;
        }

        return ::mysql_ping(native_) == 0;
    }

    bool reset()
    {
        if ( native_ == 0 ) {
            return false;
        }

        if ( ::mysql_ping(native_) != 0 ) {
            return false;
        }

        if ( native_->server_status & SERVER_STATUS_IN_TRANS ) {
            if ( ::mysql_rollback(native_) != 0 ) {
                return false;
            }
        }

        if ( !( native_->server_status & SERVER_STATUS_AUTOCOMMIT ) ) {
            if ( ::mysql_autocommit(native_, 1) != 0 ) {
                return false;
            }
        }

        if ( !database_.empty()
                && ( native_->db == 0 || database_ != native_->db ) ) {
            if ( ::mysql_select_db(native_, database_.c_str()) != 0 ) {
                return false;
            }
        }

        return true;
    }

    void close()
    {
        if ( native_ == 0 ) {
            return;
        }

        ::mysql_close(native_);
        native_ = 0;
    }

    std::shared_ptr<stmt> prepare(const std::string& sql)
    {
        if ( native_ == 0 ) {
            throw std::runtime_error("mysql connection is closed");
        }

        if ( ::mysql_ping(native_) != 0 ) {
            throw_error("mysql connection is invalid");
        }

        std::shared_ptr<connection> self = shared_from_this();

        return std::shared_ptr<stmt>(
            new stmt(native_, sql),
            [self](stmt* statement) {
                (void)self;
                delete statement;
            });
    }

    MYSQL* native_handle() const
    {
        return native_;
    }

private:
    void fail(const std::string& context)
    {
        std::string message = context;

        if ( native_ != 0 ) {
            unsigned int code = ::mysql_errno(native_);
            const char* error = ::mysql_error(native_);

            if ( error != 0 && error[0] != '\0' ) {
                message += " : ";
                message += error;
            }

            message += " (errno " + std::to_string(code) + ")";
        }

        close();
        throw std::runtime_error(message);
    }

    void throw_error(const std::string& context) const
    {
        std::string message = context;

        if ( native_ != 0 ) {
            unsigned int code = ::mysql_errno(native_);
            const char* error = ::mysql_error(native_);

            if ( error != 0 && error[0] != '\0' ) {
                message += " : ";
                message += error;
            }

            message += " (errno " + std::to_string(code) + ")";
        }

        throw std::runtime_error(message);
    }

private:
    MYSQL* native_;
    std::string database_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_CONNECTION_HPP_
