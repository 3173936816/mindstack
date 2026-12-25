#include <string>
#include <memory>
#include <utility>
#include <cstddef>

#include <mysql.h>

#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/value.hpp"
#include "mindstack/core/db/mysql/detail/result.hpp"
#include "mindstack/core/db/mysql/detail/connection.hpp"
#include "mindstack/core/db/mysql/detail/mysql_util.hpp"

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

inline connection::connection() :
    handle_(0) {}

inline connection::~connection()
{
    close();
}

inline void connection::connect(const connection_config& config)
{
    close();

    MYSQL* handle = mysql_init(0);

    if ( handle == 0 ) {
        throw db_error("db::connection::connect : mysql_init failed");
    }

    unsigned int connect_timeout = config.connect_timeout;
    mysql_options(handle, MYSQL_OPT_CONNECT_TIMEOUT, &connect_timeout);

    if ( !config.charset.empty() ) {
        mysql_options(handle, MYSQL_SET_CHARSET_NAME, config.charset.c_str());
    }

    if ( mysql_real_connect(handle,
            config.host.empty() ? 0 : config.host.c_str(),
            config.user.empty() ? 0 : config.user.c_str(),
            config.password.empty() ? 0 : config.password.c_str(),
            config.database.empty() ? 0 : config.database.c_str(),
            config.port,
            config.unix_socket.empty() ? 0 : config.unix_socket.c_str(),
            0) == 0 ) {
        unsigned int code = mysql_errno(handle);
        std::string message = mysql_error(handle);
        const char* state_ptr = mysql_sqlstate(handle);
        std::string state = state_ptr ? state_ptr : "";

        mysql_close(handle);

        std::string context = "db::connection::connect : ";
        context += config.user;
        context += "@";
        context += config.host;
        context += ":";
        context += std::to_string(config.port);
        context += "/";
        context += config.database;

        throw_db_error(std::move(context), code,
            message.c_str(), state.c_str());
    }

    handle_ = handle;
}

inline void connection::close()
{
    if ( handle_ != 0 ) {
        mysql_close(handle_);
        handle_ = 0;
    }
}

inline bool connection::is_connected() const
{
    return handle_ != 0;
}

inline statement::sptr_type connection::prepare(std::string sql)
{
    check_connected("db::connection::prepare");

    return std::make_shared<statement>(handle_, std::move(sql));
}

inline void connection::query(const std::string& sql, result& out)
{
    check_connected("db::connection::query");

    if ( mysql_real_query(handle_, sql.c_str(),
            static_cast<unsigned long>(sql.size())) != 0 ) {
        check_error("db::connection::query");
    }

    MYSQL_RES* res = mysql_store_result(handle_);

    if ( res == 0 ) {
        if ( mysql_field_count(handle_) != 0 ) {
            check_error("db::connection::query : store result");
        }

        out.clear();
        return;
    }

    try {
        unsigned int field_count = mysql_num_fields(res);
        MYSQL_FIELD* fields = mysql_fetch_fields(res);

        out.clear();

        for ( unsigned int i = 0; i < field_count; ++i ) {
            std::string name = fields[i].name
                ? std::string(fields[i].name, fields[i].name_length)
                : std::string();
            out.add_column(std::move(name));
        }

        for ( ;; ) {
            MYSQL_ROW row = mysql_fetch_row(res);

            if ( row == 0 ) {
                break;
            }

            unsigned long* lengths = mysql_fetch_lengths(res);
            result::row_type out_row;
            out_row.reserve(field_count);

            for ( unsigned int i = 0; i < field_count; ++i ) {
                if ( row[i] == 0 ) {
                    value cell;
                    cell.set_null();
                    out_row.push_back(std::move(cell));
                    continue;
                }

                std::string data(row[i],
                    static_cast<std::size_t>(lengths[i]));
                value cell;
                make_value_from_field(fields[i], std::move(data), cell);
                out_row.push_back(std::move(cell));
            }

            out.add_row(std::move(out_row));
        }

        if ( mysql_errno(handle_) != 0 ) {
            check_error("db::connection::query : fetch row");
        }

        mysql_free_result(res);
    } catch ( ... ) {
        mysql_free_result(res);
        throw;
    }
}

inline void connection::execute(const std::string& sql)
{
    check_connected("db::connection::execute");

    if ( mysql_real_query(handle_, sql.c_str(),
            static_cast<unsigned long>(sql.size())) != 0 ) {
        check_error("db::connection::execute");
    }

    MYSQL_RES* res = mysql_store_result(handle_);

    if ( res != 0 ) {
        mysql_free_result(res);
        return;
    }

    if ( mysql_field_count(handle_) != 0 ) {
        check_error("db::connection::execute : store result");
    }
}

inline void connection::begin_transaction()
{
    execute("START TRANSACTION");
}

inline void connection::commit()
{
    execute("COMMIT");
}

inline void connection::rollback()
{
    execute("ROLLBACK");
}

inline unsigned long long connection::get_affected_rows() const
{
    if ( handle_ == 0 ) {
        return 0;
    }

    my_ulonglong rows = mysql_affected_rows(handle_);

    if ( rows == static_cast<my_ulonglong>(-1) ) {
        return 0;
    }

    return static_cast<unsigned long long>(rows);
}

inline unsigned long long connection::get_insert_id() const
{
    if ( handle_ == 0 ) {
        return 0;
    }

    return static_cast<unsigned long long>(mysql_insert_id(handle_));
}

inline MYSQL* connection::get_native_handle() const
{
    return handle_;
}

inline void connection::check_connected(const std::string& context) const
{
    if ( handle_ == 0 ) {
        throw db_error(context + " : connection is not connected");
    }
}

inline void connection::check_error(const std::string& context) const
{
    if ( handle_ == 0 ) {
        throw db_error(context + " : connection is not connected");
    }

    unsigned int code = mysql_errno(handle_);
    const char* message = mysql_error(handle_);
    const char* state = mysql_sqlstate(handle_);

    throw_db_error(context, code, message, state);
}

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack
