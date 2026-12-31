#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_STMT_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_STMT_HPP_

#include <list>
#include <string>
#include <vector>
#include <cstddef>
#include <utility>
#include <cstring>
#include <stdexcept>

#include <mysql.h>

#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace db
{
namespace mysql
{
namespace detail
{

class stmt :
    private noncopyable
{
private:
    struct param
    {
        enum kind
        {
            null_kind,
            signed_kind,
            unsigned_kind,
            real_kind,
            text_kind
        };

        kind param_kind;
        my_bool is_null;
        unsigned long length;
        long long signed_value;
        unsigned long long unsigned_value;
        double double_value;
        std::string text_value;

        param() :
            param_kind(null_kind),
            is_null(1),
            length(0),
            signed_value(0),
            unsigned_value(0),
            double_value(0),
            text_value() {}
    };

public:
    explicit stmt(MYSQL* mysql) :
        stmt_(0),
        sql_(),
        params_(),
        executed_(false)
    {
        if ( mysql == 0 ) {
            throw std::runtime_error("stmt : mysql is null");
        }

        stmt_ = ::mysql_stmt_init(mysql);

        if ( stmt_ == 0 ) {
            throw std::runtime_error("stmt : mysql_stmt_init failed");
        }
    }

    stmt(MYSQL* mysql, const std::string& sql) :
        stmt(mysql)
    {
        prepare(sql);
    }

    ~stmt()
    {
        if ( stmt_ != 0 ) {
            (void)::mysql_stmt_close(stmt_);
            stmt_ = 0;
        }
    }

    void prepare(const std::string& sql)
    {
        if ( stmt_ == 0 ) {
            throw std::runtime_error("stmt::prepare : statement is closed");
        }

        if ( ::mysql_stmt_prepare(stmt_, sql.c_str(),
                static_cast<unsigned long>(sql.size())) != 0 ) {
            check_error("stmt::prepare : " + sql);
        }

        sql_ = sql;
        params_.clear();
        executed_ = false;
    }

    void reset()
    {
        if ( stmt_ == 0 ) {
            return;
        }

        if ( ::mysql_stmt_reset(stmt_) != 0 ) {
            check_error("stmt::reset");
        }

        params_.clear();
        executed_ = false;
    }

    stmt& bind_null()
    {
        before_bind();

        param item;
        item.param_kind = param::null_kind;
        item.is_null = 1;
        params_.push_back(std::move(item));

        return *this;
    }

    stmt& bind_int(long long data)
    {
        before_bind();

        param item;
        item.param_kind = param::signed_kind;
        item.is_null = 0;
        item.signed_value = data;
        params_.push_back(std::move(item));

        return *this;
    }

    stmt& bind_uint(unsigned long long data)
    {
        before_bind();

        param item;
        item.param_kind = param::unsigned_kind;
        item.is_null = 0;
        item.unsigned_value = data;
        params_.push_back(std::move(item));

        return *this;
    }

    stmt& bind_double(double data)
    {
        before_bind();

        param item;
        item.param_kind = param::real_kind;
        item.is_null = 0;
        item.double_value = data;
        params_.push_back(std::move(item));

        return *this;
    }

    stmt& bind_string(std::string data)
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

    void execute()
    {
        if ( stmt_ == 0 ) {
            throw std::runtime_error(
                "stmt::execute : statement is not prepared");
        }

        executed_ = true;

        unsigned long param_count = ::mysql_stmt_param_count(stmt_);

        if ( params_.size() != param_count ) {
            throw std::runtime_error(
                "stmt::execute : parameter count mismatch : expected "
                + std::to_string(param_count) + ", got "
                + std::to_string(params_.size()));
        }

        bind_params();

        if ( ::mysql_stmt_execute(stmt_) != 0 ) {
            check_error("stmt::execute");
        }
    }

    unsigned long long get_affected_rows() const
    {
        if ( stmt_ == 0 ) {
            return 0;
        }

        my_ulonglong rows = ::mysql_stmt_affected_rows(stmt_);

        if ( rows == static_cast<my_ulonglong>(-1) ) {
            return 0;
        }

        return static_cast<unsigned long long>(rows);
    }

    unsigned long long get_insert_id() const
    {
        if ( stmt_ == 0 ) {
            return 0;
        }

        return static_cast<unsigned long long>(
            ::mysql_stmt_insert_id(stmt_));
    }

    const std::string& get_sql() const
    {
        return sql_;
    }

    MYSQL_STMT* native_handle() const
    {
        return stmt_;
    }

private:
    void before_bind()
    {
        if ( executed_ ) {
            params_.clear();
            executed_ = false;
        }
    }

    void bind_params()
    {
        if ( params_.empty() ) {
            return;
        }

        std::vector<MYSQL_BIND> binds(params_.size());
        std::size_t index = 0;

        for ( auto iter = params_.begin();
                iter != params_.end(); ++iter, ++index ) {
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
                    bind.buffer = item.text_value.empty()
                        ? const_cast<char*>("")
                        : const_cast<char*>(item.text_value.data());
                    bind.buffer_length = item.length;
                    bind.length = &item.length;
                    break;
                }
            }
        }

        if ( ::mysql_stmt_bind_param(stmt_, &binds[0]) != 0 ) {
            check_error("stmt::bind_params");
        }
    }

    void check_error(const std::string& context) const
    {
        if ( stmt_ == 0 ) {
            throw std::runtime_error(context + " : statement is closed");
        }

        unsigned int code = ::mysql_stmt_errno(stmt_);
        const char* message = ::mysql_stmt_error(stmt_);
        const char* state = ::mysql_stmt_sqlstate(stmt_);

        std::string text = context;

        if ( message != 0 && message[0] != '\0' ) {
            text += " : ";
            text += message;
        }

        text += " (errno " + std::to_string(code);

        if ( state != 0 && state[0] != '\0' ) {
            text += ", sqlstate ";
            text += state;
        }

        text += ")";

        throw std::runtime_error(text);
    }

private:
    MYSQL_STMT* stmt_;

    std::string sql_;
    std::list<param> params_;

    bool executed_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_STMT_HPP_
