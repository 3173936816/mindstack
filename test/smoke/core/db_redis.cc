#include <list>
#include <map>
#include <poll.h>
#include <mutex>
#include <string>
#include <thread>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/db/redis/redis.hpp"

using namespace mindstack::core;
using namespace mindstack::core::db::redis;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++g_checks;                                                     \
        if ( !(cond) ) {                                                \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": " #cond << std::endl;                       \
        }                                                               \
    } while ( 0 )

template <
    typename Expected,
    typename Actual
>
static void check_eq(const char* file,
    int line, const char* expected_expr,
    const char* actual_expr, const Expected& expected,
    const Actual& actual)
{
    ++g_checks;
    if ( !(expected == actual) ) {
        ++g_failures;
        std::cerr << "FAILED " << file << ":" << line << ": "
                  << expected_expr << " == " << actual_expr << std::endl
                  << "  expected: " << expected << std::endl
                  << "  actual  : " << actual << std::endl;
    }
}

#define CHECK_EQ(expected, actual) \
    check_eq(__FILE__, __LINE__, #expected, #actual, (expected), (actual))

#define CHECK_THROW(expr, extype)                                       \
    do {                                                                \
        ++g_checks;                                                     \
        bool caught_ = false;                                           \
        try {                                                           \
            expr;                                                       \
        } catch ( const extype& ) {                                     \
            caught_ = true;                                             \
        } catch ( ... ) {                                               \
        }                                                               \
        if ( !caught_ ) {                                               \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": expected " #extype " from " #expr          \
                      << std::endl;                                     \
        }                                                               \
    } while ( 0 )

static bool read_line(int fd, std::atomic<bool>& running, std::string& line)
{
    line.clear();

    for ( ;; ) {
        char ch = 0;
        ssize_t ret = ::recv(fd, &ch, 1, 0);

        if ( ret == 1 ) {
            if ( ch == '\n' ) {
                break;
            }

            line.push_back(ch);

            if ( line.size() > 1024 * 1024 ) {
                return false;
            }

            continue;
        }

        if ( ret < 0 && errno == EINTR ) {
            continue;
        }

        if ( ret < 0 && ( errno == EAGAIN || errno == EWOULDBLOCK ) ) {
            if ( !running.load() ) {
                return false;
            }

            continue;
        }

        return false;
    }

    if ( !line.empty() && line[line.size() - 1] == '\r' ) {
        line.erase(line.size() - 1);
    }

    return true;
}

static bool read_exact(int fd, std::atomic<bool>& running, char* data,
    std::size_t size)
{
    std::size_t offset = 0;

    while ( offset < size ) {
        ssize_t ret = ::recv(fd, data + offset, size - offset, 0);

        if ( ret > 0 ) {
            offset += static_cast<std::size_t>(ret);
            continue;
        }

        if ( ret < 0 && errno == EINTR ) {
            continue;
        }

        if ( ret < 0 && ( errno == EAGAIN || errno == EWOULDBLOCK ) ) {
            if ( !running.load() ) {
                return false;
            }

            continue;
        }

        return false;
    }

    return true;
}

static bool send_all(int fd, const std::string& data)
{
    std::size_t offset = 0;

    while ( offset < data.size() ) {
        ssize_t ret = ::send(fd, data.data() + offset,
            data.size() - offset, 0);

        if ( ret > 0 ) {
            offset += static_cast<std::size_t>(ret);
            continue;
        }

        if ( ret < 0 && errno == EINTR ) {
            continue;
        }

        return false;
    }

    return true;
}

static std::string bulk_reply(const std::string& data)
{
    return "$" + std::to_string(data.size()) + "\r\n" + data + "\r\n";
}

static std::string array_reply(const std::list<std::string>& elements)
{
    std::string result = "*" + std::to_string(elements.size()) + "\r\n";

    for ( auto iter = elements.begin(); iter != elements.end(); ++iter ) {
        result += bulk_reply(*iter);
    }

    return result;
}

class fake_redis_server
{
public:
    fake_redis_server() :
        listen_fd_(-1),
        port_(0),
        running_(false),
        threads_mutex_(),
        state_mutex_(),
        worker_threads_(),
        strings_(),
        lists_(),
        command_counts_(),
        accept_thread_()
    {
        listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);

        if ( listen_fd_ < 0 ) {
            throw std::runtime_error("fake redis : socket failed");
        }

        int reuse = 1;
        ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR,
            &reuse, sizeof(reuse));

        struct sockaddr_in address;
        std::memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = 0;

        if ( ::bind(listen_fd_,
                reinterpret_cast<struct sockaddr*>(&address),
                sizeof(address)) != 0 ) {
            ::close(listen_fd_);
            listen_fd_ = -1;
            throw std::runtime_error("fake redis : bind failed");
        }

        if ( ::listen(listen_fd_, 16) != 0 ) {
            ::close(listen_fd_);
            listen_fd_ = -1;
            throw std::runtime_error("fake redis : listen failed");
        }

        socklen_t length = sizeof(address);

        if ( ::getsockname(listen_fd_,
                reinterpret_cast<struct sockaddr*>(&address),
                &length) != 0 ) {
            ::close(listen_fd_);
            listen_fd_ = -1;
            throw std::runtime_error("fake redis : getsockname failed");
        }

        port_ = ntohs(address.sin_port);
        running_.store(true);
        accept_thread_ = std::thread(&fake_redis_server::accept_loop, this);
    }

    ~fake_redis_server()
    {
        stop();
    }

    int get_port() const
    {
        return port_;
    }

    int get_command_count(const std::string& name)
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        auto iter = command_counts_.find(name);

        if ( iter == command_counts_.end() ) {
            return 0;
        }

        return iter->second;
    }

    void stop()
    {
        if ( !running_.exchange(false) ) {
            return;
        }

        if ( accept_thread_.joinable() ) {
            accept_thread_.join();
        }

        if ( listen_fd_ >= 0 ) {
            ::close(listen_fd_);
            listen_fd_ = -1;
        }

        std::list<std::thread> threads;

        {
            std::lock_guard<std::mutex> lock(threads_mutex_);
            threads.swap(worker_threads_);
        }

        for ( auto iter = threads.begin(); iter != threads.end(); ++iter ) {
            if ( iter->joinable() ) {
                iter->join();
            }
        }
    }

private:
    void accept_loop()
    {
        while ( running_.load() ) {
            struct pollfd fd;
            fd.fd = listen_fd_;
            fd.events = POLLIN;
            fd.revents = 0;

            int ret = ::poll(&fd, 1, 50);

            if ( ret < 0 && errno == EINTR ) {
                continue;
            }

            if ( ret <= 0 ) {
                continue;
            }

            int client_fd = ::accept(listen_fd_, 0, 0);

            if ( client_fd < 0 ) {
                continue;
            }

            struct timeval timeout;
            timeout.tv_sec = 0;
            timeout.tv_usec = 200000;
            ::setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO,
                &timeout, sizeof(timeout));

            std::lock_guard<std::mutex> lock(threads_mutex_);
            worker_threads_.push_back(std::thread(
                &fake_redis_server::client_loop, this, client_fd));
        }
    }

    bool read_command(int fd, std::list<std::string>& args)
    {
        std::string line;

        if ( !read_line(fd, running_, line) ) {
            return false;
        }

        if ( line.empty() || line[0] != '*' ) {
            return false;
        }

        char* end = 0;
        long count = std::strtol(line.c_str() + 1, &end, 10);

        if ( count <= 0 ) {
            return false;
        }

        for ( long i = 0; i < count; ++i ) {
            if ( !read_line(fd, running_, line) ) {
                return false;
            }

            if ( line.empty() || line[0] != '$' ) {
                return false;
            }

            long size = std::strtol(line.c_str() + 1, &end, 10);

            if ( size < 0 ) {
                return false;
            }

            std::string data(static_cast<std::size_t>(size), '\0');

            if ( size > 0
                    && !read_exact(fd, running_, &data[0],
                        static_cast<std::size_t>(size)) ) {
                return false;
            }

            char crlf[2];

            if ( !read_exact(fd, running_, crlf, sizeof(crlf)) ) {
                return false;
            }

            args.push_back(std::move(data));
        }

        return true;
    }

    void client_loop(int fd)
    {
        while ( running_.load() ) {
            std::list<std::string> args;

            if ( !read_command(fd, args) ) {
                break;
            }

            std::string reply = dispatch(args);

            if ( !send_all(fd, reply) ) {
                break;
            }
        }

        ::close(fd);
    }

    std::string dispatch(const std::list<std::string>& args)
    {
        if ( args.empty() ) {
            return "-ERR empty command\r\n";
        }

        std::string command = args.front();

        for ( std::size_t i = 0; i < command.size(); ++i ) {
            command[i] = static_cast<char>(
                std::toupper(static_cast<unsigned char>(command[i])));
        }

        std::lock_guard<std::mutex> lock(state_mutex_);
        ++command_counts_[command];

        if ( command == "PING" ) {
            return "+PONG\r\n";
        }

        if ( command == "AUTH" || command == "SELECT" ) {
            return "+OK\r\n";
        }

        if ( command == "FLUSHDB" ) {
            strings_.clear();
            lists_.clear();
            return "+OK\r\n";
        }

        if ( command == "SET" && args.size() >= 3 ) {
            auto iter = args.begin();
            ++iter;
            std::string key = *iter;
            ++iter;
            strings_[key] = *iter;
            return "+OK\r\n";
        }

        if ( command == "GET" && args.size() >= 2 ) {
            auto iter = args.begin();
            ++iter;
            auto found = strings_.find(*iter);

            if ( found == strings_.end() ) {
                return "$-1\r\n";
            }

            return bulk_reply(found->second);
        }

        if ( command == "INCR" && args.size() >= 2 ) {
            auto iter = args.begin();
            ++iter;
            std::string key = *iter;
            long long value = 0;
            auto found = strings_.find(key);

            if ( found != strings_.end() ) {
                char* end = 0;
                errno = 0;
                value = std::strtoll(found->second.c_str(), &end, 10);

                if ( errno == ERANGE || end == found->second.c_str()
                        || *end != '\0' ) {
                    return "-ERR value is not an integer or out of range\r\n";
                }
            }

            ++value;
            strings_[key] = std::to_string(value);
            return ":" + std::to_string(value) + "\r\n";
        }

        if ( command == "RPUSH" && args.size() >= 3 ) {
            auto iter = args.begin();
            ++iter;
            std::string key = *iter;
            ++iter;
            std::list<std::string>& values = lists_[key];

            for ( ; iter != args.end(); ++iter ) {
                values.push_back(*iter);
            }

            return ":" + std::to_string(values.size()) + "\r\n";
        }

        if ( command == "LRANGE" && args.size() >= 4 ) {
            auto iter = args.begin();
            ++iter;
            std::string key = *iter;
            ++iter;
            long long start = std::strtoll(iter->c_str(), 0, 10);
            ++iter;
            long long stop = std::strtoll(iter->c_str(), 0, 10);
            auto found = lists_.find(key);
            std::list<std::string> empty;

            if ( found == lists_.end() ) {
                return array_reply(empty);
            }

            const std::list<std::string>& values = found->second;
            long long size = static_cast<long long>(values.size());

            if ( start < 0 ) {
                start += size;
            }

            if ( stop < 0 ) {
                stop += size;
            }

            if ( start < 0 ) {
                start = 0;
            }

            if ( stop >= size ) {
                stop = size - 1;
            }

            std::list<std::string> result;

            if ( start <= stop ) {
                long long index = 0;

                for ( auto value_iter = values.begin();
                        value_iter != values.end();
                        ++value_iter, ++index ) {
                    if ( index >= start && index <= stop ) {
                        result.push_back(*value_iter);
                    }
                }
            }

            return array_reply(result);
        }

        return "-ERR unknown command\r\n";
    }

private:
    int listen_fd_;
    int port_;
    std::atomic<bool> running_;

    std::mutex threads_mutex_;
    std::mutex state_mutex_;
    std::list<std::thread> worker_threads_;

    std::map<std::string, std::string> strings_;
    std::map<std::string, std::list<std::string>> lists_;
    std::map<std::string, int> command_counts_;

    std::thread accept_thread_;
};

static void print_result(const char* name, int checks, int failures)
{
    if ( failures == 0 ) {
        std::cout << "[  OK  ] " << name << " (" << checks << " checks)"
                  << std::endl;
    } else {
        std::cout << "[ FAIL ] " << name << " ("
                  << failures << " of " << checks << " checks failed)"
                  << std::endl;
    }
}

int main()
{
    fake_redis_server server;
    json_type config = json_type::parse(
        "{"
        "\"db\":{\"redis\":{"
        "\"enable\":true,"
        "\"host\":\"127.0.0.1\","
        "\"port\":" + std::to_string(server.get_port()) + ","
        "\"username\":\"app\","
        "\"password\":\"secret\","
        "\"database\":2,"
        "\"connect_timeout\":2,"
        "\"timeout\":2,"
        "\"pool_size\":2"
        "}}"
        "}");

    MINDSTACK_DB_REDIS_POOL().load_config_from_json(config);
    MINDSTACK_DB_REDIS_POOL().start();

    CHECK(server.get_command_count("AUTH") >= 2);
    CHECK(server.get_command_count("SELECT") >= 2);

    int checks_before = g_checks;
    int failures_before = g_failures;
    std::cout << "[ RUN  ] redis_commands" << std::endl;

    {
        std::shared_ptr<connection> conn =
            MINDSTACK_DB_REDIS_POOL().acquire();
        value reply;

        conn->command({"PING"}, reply);
        CHECK(reply.is_status());
        CHECK_EQ(std::string("PONG"), reply.as_string());

        conn->command({"FLUSHDB"}, reply);
        CHECK_EQ(std::string("OK"), reply.as_string());

        conn->command({"SET", "name", "alice"}, reply);
        CHECK(reply.is_status());
        CHECK_EQ(std::string("OK"), reply.as_string());

        conn->command({"GET", "name"}, reply);
        CHECK(reply.is_string());
        CHECK_EQ(std::string("alice"), reply.as_string());

        conn->command({"GET", "missing"}, reply);
        CHECK(reply.is_null());

        std::string binary("a\0b", 3);
        std::list<std::string> binary_args;
        binary_args.push_back("SET");
        binary_args.push_back("binary");
        binary_args.push_back(binary);
        conn->command(binary_args, reply);

        std::list<std::string> get_binary_args;
        get_binary_args.push_back("GET");
        get_binary_args.push_back("binary");
        conn->command(get_binary_args, reply);
        CHECK(reply.is_string());
        CHECK_EQ(binary, reply.as_string());

        CHECK_THROW(conn->command({"INCR", "name"}, reply), db_error);

        conn->command({"INCR", "counter"}, reply);
        CHECK(reply.is_integer());
        CHECK_EQ(1LL, reply.as_int64());

        conn->command({"INCR", "counter"}, reply);
        CHECK_EQ(2LL, reply.as_int64());

        conn->command({"RPUSH", "list", "a", "b", "c"}, reply);
        CHECK_EQ(3LL, reply.as_int64());

        conn->command({"LRANGE", "list", "0", "-1"}, reply);
        CHECK(reply.is_array());
        CHECK_EQ(static_cast<std::size_t>(3), reply.get_element_count());
        CHECK_EQ(std::string("a"), reply.get_element(0).as_string());
        CHECK_EQ(std::string("b"), reply.get_element(1).as_string());
        CHECK_EQ(std::string("c"), reply.get_element(2).as_string());

        CHECK_THROW(conn->command(std::list<std::string>(), reply),
            db_error);
        CHECK_THROW(conn->command({"NO_SUCH_COMMAND"}, reply), db_error);
    }

    print_result("redis_commands",
        g_checks - checks_before, g_failures - failures_before);

    checks_before = g_checks;
    failures_before = g_failures;
    std::cout << "[ RUN  ] redis_pool" << std::endl;

    {
        std::shared_ptr<connection> first =
            MINDSTACK_DB_REDIS_POOL().acquire();
        std::shared_ptr<connection> second =
            MINDSTACK_DB_REDIS_POOL().acquire();
        value reply;

        first->command({"PING"}, reply);
        CHECK_EQ(std::string("PONG"), reply.as_string());
        second->command({"PING"}, reply);
        CHECK_EQ(std::string("PONG"), reply.as_string());
    }

    {
        std::shared_ptr<connection> reused =
            MINDSTACK_DB_REDIS_POOL().acquire();
        value reply;

        reused->command({"GET", "name"}, reply);
        CHECK_EQ(std::string("alice"), reply.as_string());
    }

    MINDSTACK_DB_REDIS_POOL().stop();
    CHECK_THROW(MINDSTACK_DB_REDIS_POOL().acquire(), db_error);

    print_result("redis_pool",
        g_checks - checks_before, g_failures - failures_before);

    checks_before = g_checks;
    failures_before = g_failures;
    std::cout << "[ RUN  ] redis_direct_connection" << std::endl;

    {
        connection direct;
        connection_config cfg;
        cfg.host = "127.0.0.1";
        cfg.port = server.get_port();
        cfg.connect_timeout = 2;
        cfg.timeout = 2;

        direct.connect(cfg);
        CHECK(direct.is_connected());

        value reply;
        direct.command({"PING"}, reply);
        CHECK_EQ(std::string("PONG"), reply.as_string());

        direct.close();
        CHECK(!direct.is_connected());
        CHECK_THROW(direct.command({"PING"}, reply), db_error);
    }

    print_result("redis_direct_connection",
        g_checks - checks_before, g_failures - failures_before);

    server.stop();

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
