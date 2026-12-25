#include <list>
#include <string>
#include <vector>
#include <utility>
#include <cstring>
#include <cstddef>

#include <mysql.h>

#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/value.hpp"
#include "mindstack/core/db/mysql/detail/result.hpp"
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

inline statement::statement(MYSQL* mysql, std::string sql) :
    stmt_(0),
    sql_(std::move(sql)),
    params_(),
    executed_(false)
{
    if ( mysql == 0 ) {
        throw db_error("db::statement::statement : connection is null");
    }

    stmt_ = mysql_stmt_init(mysql);

    if ( stmt_ == 0 ) {
        throw db_error("db::statement::statement : mysql_stmt_init failed");
    }

    if ( mysql_stmt_prepare(stmt_, sql_.c_str(),
            static_cast<unsigned long>(sql_.size())) != 0 ) {
        unsigned int code = mysql_stmt_errno(stmt_);
        std::string message = mysql_stmt_error(stmt_);
        const char* state_ptr = mysql_stmt_sqlstate(stmt_);
        std::string state = state_ptr ? state_ptr : "";

        (void)mysql_stmt_close(stmt_);
        stmt_ = 0;

        throw_db_error("db::statement::prepare : " + sql_,
            code, message.c_str(), state.c_str());
    }
}

inline statement::~statement()
{
    if ( stmt_ != 0 ) {
        (void)mysql_stmt_close(stmt_);
        stmt_ = 0;
    }
}

inline void statement::reset()
{
    if ( stmt_ != 0 && mysql_stmt_reset(stmt_) != 0 ) {
        check_error("db::statement::reset");
    }

    params_.clear();
    executed_ = false;
}

inline statement& statement::bind_null()
{
    before_bind();

    param item;
    item.param_kind = param::null_kind;
    item.is_null = 1;
    params_.push_back(std::move(item));

    return *this;
}

inline statement& statement::bind_int(long long data)
{
    before_bind();

    param item;
    item.param_kind = param::signed_kind;
    item.is_null = 0;
    item.signed_value = data;
    params_.push_back(std::move(item));

    return *this;
}

inline statement& statement::bind_uint(unsigned long long data)
{
    before_bind();

    param item;
    item.param_kind = param::unsigned_kind;
    item.is_null = 0;
    item.unsigned_value = data;
    params_.push_back(std::move(item));

    return *this;
}

inline statement& statement::bind_double(double data)
{
    before_bind();

    param item;
    item.param_kind = param::real_kind;
    item.is_null = 0;
    item.double_value = data;
    params_.push_back(std::move(item));

    return *this;
}

inline statement& statement::bind_string(std::string data)
{
    before_bind();

    param item;
    item.param_kind = param::text_kind;
    item.is_null = 0;
    item.length = static_cast<unsigned long>(data.size());
    item.text_value = std::move(data);
    params_.push_back(std::move(item));

    return *this;
}

inline void statement::execute()
{
    execute_internal();

    if ( mysql_stmt_field_count(stmt_) != 0 ) {
        (void)mysql_stmt_free_result(stmt_);
        throw db_error(
            "db::statement::execute : statement returns a result set, "
            "use execute_query");
    }
}

inline void statement::execute_query(result& out)
{
    out.clear();
    execute_internal();

    if ( mysql_stmt_field_count(stmt_) == 0 ) {
        return;
    }

    fetch_result(out);
}

inline unsigned long long statement::get_affected_rows() const
{
    if ( stmt_ == 0 ) {
        return 0;
    }

    my_ulonglong rows = mysql_stmt_affected_rows(stmt_);

    if ( rows == static_cast<my_ulonglong>(-1) ) {
        return 0;
    }

    return static_cast<unsigned long long>(rows);
}

inline unsigned long long statement::get_insert_id() const
{
    if ( stmt_ == 0 ) {
        return 0;
    }

    return static_cast<unsigned long long>(mysql_stmt_insert_id(stmt_));
}

inline const std::string& statement::get_sql() const
{
    return sql_;
}

inline void statement::before_bind()
{
    if ( executed_ ) {
        params_.clear();
        executed_ = false;
    }
}

inline void statement::bind_params()
{
    if ( params_.empty() ) {
        return;
    }

    std::vector<MYSQL_BIND> binds(params_.size());
    std::size_t index = 0;

    for ( auto iter = params_.begin(); iter != params_.end(); ++iter, ++index ) {
        MYSQL_BIND& bind = binds[index];
        param& item = *iter;

        std::memset(&bind, 0, sizeof(bind));
        bind.is_null = &item.is_null;

        switch ( item.param_kind ) {
            case param::null_kind : {
                bind.buffer_type = MYSQL_TYPE_NULL;
                break;
            }
            case param::signed_kind : {
                bind.buffer_type = MYSQL_TYPE_LONGLONG;
                bind.buffer = &item.signed_value;
                break;
            }
            case param::unsigned_kind : {
                bind.buffer_type = MYSQL_TYPE_LONGLONG;
                bind.buffer = &item.unsigned_value;
                bind.is_unsigned = 1;
                break;
            }
            case param::real_kind : {
                bind.buffer_type = MYSQL_TYPE_DOUBLE;
                bind.buffer = &item.double_value;
                break;
            }
            case param::text_kind : {
                bind.buffer_type = MYSQL_TYPE_STRING;
                bind.buffer = const_cast<char*>(item.text_value.data());
                bind.buffer_length =
                    static_cast<unsigned long>(item.text_value.size());
                bind.length = &item.length;
                break;
            }
        }
    }

    if ( mysql_stmt_bind_param(stmt_, &binds[0]) != 0 ) {
        check_error("db::statement::bind_params");
    }
}

inline void statement::execute_internal()
{
    if ( stmt_ == 0 ) {
        throw db_error("db::statement::execute : statement is not prepared");
    }

    executed_ = true;

    unsigned long param_count = mysql_stmt_param_count(stmt_);

    if ( params_.size() != param_count ) {
        throw db_error(
            "db::statement::execute : parameter count mismatch : expected "
            + std::to_string(param_count) + ", got "
            + std::to_string(params_.size()));
    }

    bind_params();

    if ( mysql_stmt_execute(stmt_) != 0 ) {
        check_error("db::statement::execute");
    }
}

inline void statement::fetch_result(result& out)
{
    MYSQL_RES* meta = mysql_stmt_result_metadata(stmt_);

    if ( meta == 0 ) {
        check_error("db::statement::fetch_result : result metadata");
    }

    try {
        MYSQL_FIELD* fields = mysql_fetch_fields(meta);
        unsigned int count = mysql_num_fields(meta);

        for ( unsigned int i = 0; i < count; ++i ) {
            std::string name = fields[i].name
                ? std::string(fields[i].name, fields[i].name_length)
                : std::string();
            out.add_column(std::move(name));
        }

        std::vector<result_column> columns(count);
        std::vector<MYSQL_BIND> binds(count);

        for ( unsigned int i = 0; i < count; ++i ) {
            MYSQL_BIND& bind = binds[i];
            result_column& column = columns[i];

            std::memset(&bind, 0, sizeof(bind));
            bind.buffer_type = MYSQL_TYPE_STRING;
            bind.buffer = column.buffer;
            bind.buffer_length =
                static_cast<unsigned long>(sizeof(column.buffer));
            bind.length = &column.length;
            bind.is_null = &column.is_null;
            bind.error = &column.error;
        }

        if ( count > 0 && mysql_stmt_bind_result(stmt_, &binds[0]) != 0 ) {
            check_error("db::statement::fetch_result : bind result");
        }

        if ( mysql_stmt_store_result(stmt_) != 0 ) {
            check_error("db::statement::fetch_result : store result");
        }

        for ( ;; ) {
            for ( unsigned int i = 0; i < count; ++i ) {
                columns[i].is_null = 0;
                columns[i].error = 0;
                columns[i].length = 0;
            }

            int ret = mysql_stmt_fetch(stmt_);

            if ( ret == MYSQL_NO_DATA ) {
                break;
            }

            if ( ret != 0 && ret != MYSQL_DATA_TRUNCATED ) {
                check_error("db::statement::fetch_result : fetch");
            }

            result::row_type row;
            row.reserve(count);

            for ( unsigned int i = 0; i < count; ++i ) {
                result_column& column = columns[i];

                if ( column.is_null ) {
                    value cell;
                    cell.set_null();
                    row.push_back(std::move(cell));
                    continue;
                }

                std::string data;

                if ( column.error || column.length > sizeof(column.buffer) ) {
                    unsigned long length = column.length;
                    data.resize(static_cast<std::size_t>(length));

                    my_bool fetch_is_null = 0;
                    my_bool fetch_error = 0;
                    unsigned long fetch_length = 0;
                    MYSQL_BIND fetch_bind;

                    std::memset(&fetch_bind, 0, sizeof(fetch_bind));
                    fetch_bind.buffer_type = MYSQL_TYPE_STRING;
                    fetch_bind.buffer = length > 0
                        ? &data[0] : static_cast<char*>(0);
                    fetch_bind.buffer_length = length;
                    fetch_bind.length = &fetch_length;
                    fetch_bind.is_null = &fetch_is_null;
                    fetch_bind.error = &fetch_error;
                    fetch_bind.offset = 0;

                    if ( mysql_stmt_fetch_column(stmt_, &fetch_bind, i, 0) != 0 ) {
                        check_error(
                            "db::statement::fetch_result : fetch column");
                    }

                    if ( fetch_is_null ) {
                        value cell;
                        cell.set_null();
                        row.push_back(std::move(cell));
                        continue;
                    }

                    data.resize(static_cast<std::size_t>(fetch_length));
                } else {
                    data.assign(column.buffer,
                        static_cast<std::size_t>(column.length));
                }

                value cell;
                make_value_from_field(fields[i], std::move(data), cell);
                row.push_back(std::move(cell));
            }

            out.add_row(std::move(row));
        }

        (void)mysql_stmt_free_result(stmt_);
        mysql_free_result(meta);
    } catch ( ... ) {
        (void)mysql_stmt_free_result(stmt_);
        mysql_free_result(meta);
        throw;
    }
}

inline void statement::check_error(const std::string& context) const
{
    if ( stmt_ == 0 ) {
        throw db_error(context + " : statement is not prepared");
    }

    unsigned int code = mysql_stmt_errno(stmt_);
    const char* message = mysql_stmt_error(stmt_);
    const char* state = mysql_stmt_sqlstate(stmt_);

    throw_db_error(context, code, message, state);
}

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack
