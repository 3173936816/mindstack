#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_STATEMENT_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_STATEMENT_HPP_

#include <list>
#include <memory>
#include <string>
#include <utility>

#include <mysql.h>

#include "mindstack/core/db/mysql/detail/result.hpp"
#include "mindstack/core/noncopyable.hpp"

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

class statement :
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

    struct result_column
    {
        my_bool is_null;
        my_bool error;
        unsigned long length;
        char buffer[256];

        result_column() :
            is_null(0),
            error(0),
            length(0),
            buffer() {}
    };

public:
    typedef std::shared_ptr<statement> sptr_type;

public:
    statement(MYSQL* mysql, std::string sql);
    ~statement();

    void reset();

    statement& bind_null();
    statement& bind_int(long long data);
    statement& bind_uint(unsigned long long data);
    statement& bind_double(double data);
    statement& bind_string(std::string data);

    void execute();
    void execute_query(result& out);

    unsigned long long get_affected_rows() const;
    unsigned long long get_insert_id() const;
    const std::string& get_sql() const;

private:
    void before_bind();
    void bind_params();
    void execute_internal();
    void fetch_result(result& out);
    void check_error(const std::string& context) const;

private:
    MYSQL_STMT* stmt_;
    std::string sql_;
    std::list<param> params_;
    bool executed_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/db/mysql/detail/impl/statement.ipp"

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_STATEMENT_HPP_
