# MindStack

MindStack 是一个基于 C++11 和 `lcy::asio` 的轻量级服务端框架，采用 header-only 模块组织，通过 JSON 配置驱动各组件启停。

## 模块一览

| 模块 | 路径 | 作用 |
| --- | --- | --- |
| network | [core/network/network.hpp](core/network/network.hpp) | HTTP 服务端（多 IO 线程）与同步 HTTP 客户端 |
| web | [core/web/web.hpp](core/web/web.hpp) | 路由、控制器、中间件、服务、助手、参数解析、Cookie、模板渲染、JSON Schema 校验、静态文件 |
| worker | [core/worker/worker.hpp](core/worker/worker.hpp) | 业务线程池 |
| schedule | [core/schedule/schedule.hpp](core/schedule/schedule.hpp) | 延迟任务与 cron 定时任务 |
| log | [core/log/log.hpp](core/log/log.hpp) | 异步日志（多 logger、多 sink、定时 flush） |
| db/mysql | [core/db/mysql/mysql.hpp](core/db/mysql/mysql.hpp) | MySQL 连接池、连接、预处理语句、查询结果 |
| db/redis | [core/db/redis/redis.hpp](core/db/redis/redis.hpp) | Redis 连接池、连接、命令与返回值 |
| init | [core/init/init.hpp](core/init/init.hpp) | 内置中间件：server message、access log、CORS |
| util | [core/util/](core/util/) | 字符串、JSON 配置校验、路径、线程名工具 |
| app | [app/](app/) | 业务层示例：controller / middleware / service / helper / schedule / view / public |

---

## 构建与运行

### 1. 安装依赖

```bash
cd deps
python3 deps_install.py
```

依赖会安装到 `deps/packages`，包括 `lcy`、`nlohmann_json`、`json-schema-validator`、`mustache`、`croncpp`、`curl`、`mariadb`、`hiredis`。

### 2. 编译

```bash
cmake -S . -B build
cmake --build build -j
```

### 3. 启动

```bash
./build/mindstack
```

`main` 会自动定位项目根目录（当前目录或可执行文件上层目录中存在 `config/config.default.json`），不需要固定从某个目录启动。

环境配置：

- 基础配置：`config/config.default.json`
- 环境覆盖：`config/config.<env>.json`
- 环境变量：`MINDSTACK_ENV`，未设置时取 `default`（当前实现只加载 default；设置 `local` / `prod` / `test` 时会加载对应 overlay 并递归合并对象，数组和标量直接覆盖）

### 4. 测试

> 脚手架打包默认不包含 `test/` 目录；只有包含测试目录的源码仓库才可执行以下步骤。

```bash
ctest --test-dir build --output-on-failure
```

- 大部分 coverage/smoke 测试自包含。
- `db_mysql_smoke_test` 需要可用 MySQL/MariaDB，可通过 `MINDSTACK_TEST_MYSQL_HOST`、`MINDSTACK_TEST_MYSQL_PORT`、`MINDSTACK_TEST_MYSQL_USER`、`MINDSTACK_TEST_MYSQL_PASSWORD` 配置连接信息（默认 `root` / `123456`）。

### 5. 脚手架工具

框架仓库自带单文件脚手架脚本 [scripts/scaffold.py](scripts/scaffold.py)，当前项目内容（排除 `test/`、`build/`、`dist/`、`logs/`、`.git/`、`.vscode/`、`deps/` 构建缓存和脚本自身）以 base64 形式直接内嵌在脚本中，离线即可生成新项目：

```bash
# 生成新项目（目录需不存在或为空）；--name 可指定项目名，默认取目录名
python3 scripts/scaffold.py new my-project
python3 scripts/scaffold.py new my-project --name my_service

# 更新脚本内嵌的脚手架模板
# 默认从当前本地仓库重新打包；不在仓库中或指定 --remote 时从 GitHub 下载最新源码
python3 scripts/scaffold.py update
python3 scripts/scaffold.py update --source /path/to/mindstack
python3 scripts/scaffold.py update --remote --repo https://github.com/3173936816/mindstack --ref dev
```

生成时会自动：

- 不包含 `test/` 目录，并从 `CMakeLists.txt` 去掉测试目标配置；
- 将 CMake 项目名、可执行文件名替换为项目名对应的合法标识符；
- 生成项目专属 `README.md`；
- 创建 `logs/.gitkeep` 并更新 `.gitignore`。

生成后执行 `cd my-project && cd deps && python3 deps_install.py` 安装依赖，再按上面的 CMake 步骤构建和运行。

---

## 框架线程结构

```text
                                  ┌──────────────────────────────────────────┐
                                  │                main thread               │
                                  │ 定位项目根目录 → 加载配置 → 加载 app 组件 │
                                  │ → 按顺序 start 各组件 → signal_ioc.run()  │
                                  │ → 收到信号后按逆序 stop 各组件 → 退出     │
                                  └───────────────┬──────────────────────────┘
                                                  │ start / stop
        ┌─────────────────────┬───────────────────┼────────────────────┬─────────────────────┐
        ▼                     ▼                   ▼                    ▼                     ▼
┌───────────────┐   ┌───────────────────┐  ┌──────────────────┐  ┌───────────────┐  ┌──────────────────┐
│  log thread   │   │ network threads   │  │ worker threads   │  │ schedule thread│  │ DB pools         │
│  (1 个)       │   │ (net_thread_num)  │  │(worker_thread_num)│  │ (1 个，可选)   │  │ (不创建线程)      │
│               │   │                   │  │                  │  │               │  │                  │
│ io_context    │   │ 每个线程一个       │  │ 每个线程一个      │  │ timer_scheduler│  │ mysql / redis    │
│ + flush timer │   │ io_context        │  │ io_context       │  │ 等待下一个      │  │ 启动时同步预热    │
│ 写 console/   │   │ + http_server     │  │ 执行业务任务      │  │ delay/cron 到期 │  │ 连接；业务线程     │
│ file sink     │   │ accept/read/write │  │ (web 路由等)      │  │               │  │ acquire/release  │
└───────▲───────┘   └─────────┬─────────┘  └────────┬─────────┘  └───────┬───────┘  └────────▲─────────┘
        │                     │                      │                    │                   │
        │ post 日志任务        │ post 路由任务          │                    │ post 到期任务       │ 同步借用连接
        │                     └──────────────────────▶│◀───────────────────┘                   │
        │                                            │──── 同步 acquire / release ────────────┘
        │                                            │──── 同步调用 http_client (curl) ───────▶ 外部 HTTP 服务
        └────────────────────────────────────────────┴──── MINDSTACK_LOG_*（任意线程）─────────
```

要点：

- **main 线程**：负责配置、组件注册、启动与停机，最后阻塞在 `signal_ioc.run()` 等待 `SIGINT`。
- **log 线程**：`MINDSTACK_LOG_*` 只是组装日志事件并 `post` 到日志线程的 `io_context`，实际格式化、写 sink、定时 flush 都在日志线程串行执行，因此 sink 不需要额外加锁。
- **network 线程**：每个线程一个 `io_context`，负责异步 accept / read / write；读完整 HTTP 请求后把路由任务 `post` 给 worker 池。
- **worker 线程**：执行 web 路由、控制器、中间件以及 schedule 投递过来的任务；HTTP 请求的控制器代码都运行在这里，长耗时操作会占用 worker。
- **schedule 线程**：只负责等待定时器和 cron 到期，到期任务通过 `MINDSTACK_WORKER_WORKERS().post(...)` 交给 worker 执行，不在 schedule 线程直接跑业务。
- **DB 连接池**：无独立线程；`start()` 在主线程同步建立 `pool_size` 个连接，运行期由业务线程同步 `acquire()`，`shared_ptr` 析构时自动归还。
- **HTTP 客户端**：`http_client::call()` 使用 libcurl 同步发起请求，在调用它的线程（通常是 worker）中阻塞执行。

---

## 模块间调度关系

```text
HTTP Client
    │ TCP/HTTP
    ▼
network IO thread                         worker pool                       web application
┌────────────────────┐   post(run_route) ┌──────────────────┐  run_route()  ┌────────────────────────────────┐
│ accept / async_read│ ─────────────────▶│ 执行 run_route    │ ────────────▶ │ global middleware              │
│                    │                   │                  │               │  → router 匹配 / 静态文件 / 404 │
│                    │◀───────────────── │                  │               │   → route middleware           │
│ async_write        │ post(on_route_done)│                 │               │    → controller handler        │
└────────────────────┘                   └────────┬─────────┘               └───────────────┬────────────────┘
         ▲                                        │                                       │
         │ 响应写回                                │ 业务内可调用                           │
         │                                        │                                       ▼
         │                                        │                     ┌──────────────────────────────┐
         │                                        │                     │ MySQL / Redis 连接池           │
         │                                        │                     │ 同步 acquire / query / command │
         │                                        │                     └──────────────────────────────┘
         │                                        │
         │                                        │  MINDSTACK_LOG_* → dispatcher post
         │                                        ▼
         │                                  ┌────────────┐
         │                                  │  log thread│ → console_sink / rotating_file_sink
         │                                  └────────────┘
         │
schedule thread
┌────────────────────┐  到期任务 post   ┌──────────────────┐
│ timer / cron 等待   │ ───────────────▶ │  worker pool     │
└────────────────────┘                   │ 执行 schedule 任务 │
                                         └──────────────────┘
```

---

## 配置总览

完整默认配置见 [config/config.default.json](config/config.default.json)。顶层结构如下：

```json
{
    "log": {
        "sinks": {},
        "loggers": {},
        "formatters": {},
        "flush_interval": 3000
    },
    "web": {
        "static_path_prefix": "app/public/",
        "not_found_page": "app/public/404.html",
        "cors": {}
    },
    "worker": {
        "worker_thread_num": 4
    },
    "schedule": {
        "enable": false
    },
    "network": {
        "net_thread_num": 2,
        "http": {
            "ip": "0.0.0.0",
            "port": 5000,
            "header_limit": 8192,
            "body_limit": 65536
        }
    },
    "db": {
        "mysql": {},
        "redis": {}
    }
}
```

所有模块的 `load_config_from_json(const json_type&)` 都会校验字段类型、必填项和数值范围，配置错误时抛出 `std::runtime_error`。

---

## 启动与停机顺序

[main.cc](main.cc) 中的顺序：

```text
启动:
  1. 加载配置（default + 可选 env overlay）
  2. 各模块 load_config_from_json
  3. 加载 core / app 组件（注册中间件、控制器、服务、助手、定时任务）
  4. MINDSTACK_LOG_DISPATCHER().start()
  5. MINDSTACK_DB_MYSQL_POOL().start()      // 同步预热连接
  6. MINDSTACK_DB_REDIS_POOL().start()      // 同步预热连接
  7. MINDSTACK_WORKER_WORKERS().start()
  8. MINDSTACK_SCHEDULE_SCHEDULER().start()
  9. MINDSTACK_NETWORK_SERVER().start()
 10. signal_ioc.run() 等待退出信号

停机:
  network → schedule → workers → redis → mysql → log（均 join 对应线程）
```

> 连接池 `start()`/`stop()` 不额外加锁，依赖上述调用约定：`start()` 在业务线程启动前调用，`stop()` 在所有使用方线程停止并 join 后调用。

---

## 模块使用示例

> 以下示例默认已 `using namespace mindstack;`，数据库示例另加对应的 `using namespace mindstack::db::mysql;` / `using namespace mindstack::db::redis;`。

### 1. 日志 log

头文件：

```cpp
#include "mindstack/core/log/log.hpp"
```

配置（`config/config.default.json` 的 `log` 段）：

```json
{
    "log": {
        "formatters": {
            "simple": "[%d{%Y-%m-%d %H:%M:%S}] [%l] [%c] %m%E"
        },
        "sinks": {
            "console": {
                "type": "console",
                "formatter": "simple"
            },
            "file": {
                "type": "rotating_file",
                "file": "logs/mindstack.log",
                "max_file_size": 10485760,
                "max_file_count": 8,
                "formatter": "default"
            }
        },
        "loggers": {
            "root": { "level": "debug", "sinks": ["console", "file"] },
            "access": { "level": "info", "sinks": ["file"] },
            "business": { "level": "debug", "sinks": ["console", "file"] }
        },
        "flush_interval": 3000
    }
}
```

字段说明：

- `sinks`：对象，key 为 sink 名称。
  - `type`: `"console"`（输出到 `std::cout`）或 `"rotating_file"`（按大小滚动文件）。
  - `rotating_file` 还支持：`file` 文件路径（父目录自动创建）、`max_file_size` 单文件字节数（默认 `0` 不滚动）、`max_file_count` 备份文件数（默认 `3`）。
  - `formatter`（可选）：可以是 `formatters` 中定义的名称、直接包含 `%` 的 pattern 字符串，或 `"default"`。
- `formatters`（可选）：命名格式化模板，值可以是字符串，或 `{ "pattern": "..." }`。
- `loggers`（必填）：对象，key 为 logger 名称。
  - `level`（可选，默认 `info`）：`trace` / `debug` / `info` / `warn` / `error` / `fatal`。
  - `sinks`（可选）：引用的 sink 名称数组。
  - `formatter`（可选）：logger 级 formatter（仅当 sink 自身未指定 formatter 时生效）。
- `flush_interval`（可选，默认 `3000`）：定时 flush 间隔，单位毫秒，必须为正整数。

格式化符：

| 占位符 | 含义 |
| --- | --- |
| `%l` | 日志级别 |
| `%p` | 进程 ID |
| `%t` | 线程 ID |
| `%d{...}` | 时间戳，`{...}` 为 `strftime` 格式 |
| `%f` | 文件名 |
| `%n` | 行号 |
| `%c` | logger 名称 |
| `%m` | 消息内容 |
| `%T` | 制表符 |
| `%E` | 换行 |
| `%%` | 字面量 `%` |

使用：

```cpp
#include "mindstack/core/log/log.hpp"

// 启动后任意线程均可调用
MINDSTACK_LOG_TRACE("root") << "trace message";
MINDSTACK_LOG_DEBUG("business") << "debug value = " << 42;
MINDSTACK_LOG_INFO("root") << "server start";
MINDSTACK_LOG_WARN("business") << "cache miss";
MINDSTACK_LOG_ERROR("root") << "request failed: " << reason;
MINDSTACK_LOG_FATAL("root") << "fatal error";

// 生命周期
MINDSTACK_LOG_DISPATCHER().load_config_from_json(config);
MINDSTACK_LOG_DISPATCHER().start();
// ... 业务运行 ...
MINDSTACK_LOG_DISPATCHER().stop();
```

---

### 2. Web

头文件：

```cpp
#include "mindstack/core/web/web.hpp"
```

配置：

```json
{
    "web": {
        "static_path_prefix": "app/public/",
        "not_found_page": "app/public/404.html",
        "cors": {
            "enable": false,
            "allow_origins": ["*"],
            "allow_methods": ["POST", "PUT", "PATCH", "DELETE"],
            "allow_headers": ["*"],
            "expose_headers": [],
            "allow_credentials": false,
            "max_age": 600
        }
    }
}
```

#### 2.1 控制器与路由

```cpp
#include "mindstack/core/web/web.hpp"

MINDSTACK_WEB_DEFINE_CONTROLLER(user_controller)
{
public:
    // GET /users/:id
    MINDSTACK_WEB_DEFINE_HANDLER(show)
    {
        std::string id = ctx.get_params().value("id", "");
        ctx.set_json_body(json_type{{"id", id}});
    }

    // POST /users
    MINDSTACK_WEB_DEFINE_HANDLER(create)
    {
        json_type body = ctx.get_body();

        if ( !body.contains("name") ) {
            ctx.set_status(status_type::bad_request);
            ctx.set_json_body(json_type{{"error", "missing name"}});
            return;
        }

        ctx.set_status(status_type::created);
        ctx.set_json_body(json_type{{"name", body["name"]}});
    }
};

// 注册：控制器类型、HTTP 方法、路由模板、处理函数、[路由级中间件...]
MINDSTACK_WEB_REGISTER_CONTROLLER(user_controller, method_type::get,
    "/users/:id", show);
MINDSTACK_WEB_REGISTER_CONTROLLER(user_controller, method_type::post,
    "/users", create);
```

路由模板规则：

- 静态路径：`/users/me`
- 参数路径：`:id`，匹配结果放入 `ctx.get_params()["id"]`
- 通配路径：`*`，剩余路径放入 `ctx.get_params()["path"]`
- 结尾 `/` 会被规范化去掉（`/users/` 等价 `/users`）

注册的宏还支持在最后追加路由级中间件类型（可变参数）：

```cpp
MINDSTACK_WEB_REGISTER_CONTROLLER(
    user_controller, method_type::get, "/users/:id", show, auth_middleware);
```

#### 2.2 context API

| 方法 | 说明 |
| --- | --- |
| `get_request()` | 原始 `request_type` |
| `get_response()` | 原始 `response_type` |
| `get_path()` | 请求路径 |
| `get_query()` | URL query 参数（JSON object） |
| `get_params()` | 路由参数（JSON object） |
| `get_body()` | 解析请求体，支持 JSON 与 `application/x-www-form-urlencoded` |
| `get_cookies()` | 全部 Cookie（JSON object） |
| `get_cookie(name)` | 指定 Cookie 值，不存在返回空字符串 |
| `get_extend()` | 自定义扩展数据（JSON object，可变） |
| `validate(rule)` | 用 JSON Schema 校验 `params + query + body`，失败自动返回 400 |
| `set_status(status)` | 设置响应状态码 |
| `set_content_type(type)` | 设置 `Content-Type` |
| `set_body(text)` | 设置响应体并更新 `Content-Length` |
| `set_json_body(json)` | 设置 JSON 响应体 |
| `render(file, data)` | 渲染 `app/view/<file>` 模板并返回 HTML |
| `render_file(path, data)` | 渲染指定路径模板并返回 HTML |

#### 2.3 中间件

```cpp
MINDSTACK_WEB_DEFINE_MIDDLEWARE(auth_middleware)
{
    std::string token = ctx.get_cookie("token");

    if ( token.empty() ) {
        ctx.set_status(status_type::unauthorized);
        ctx.set_json_body(json_type{{"error", "unauthorized"}});
        return; // 不调用 next() 即终止后续处理
    }

    ctx.get_extend()["token"] = token;
    next();
}

// 全局中间件：注册到 application，所有请求都会经过
MINDSTACK_WEB_USE(auth_middleware);
```

#### 2.4 服务和助手

```cpp
MINDSTACK_WEB_DEFINE_SERVICE(counter_service)
{
public:
    int next()
    {
        return ++value_;
    }

private:
    int value_ = 0;
};

MINDSTACK_WEB_DEFINE_HELPER(view_helper)
{
public:
    std::string format_name(const std::string& name) const
    {
        return "[" + name + "]";
    }
};

// 注册
MINDSTACK_WEB_REGISTER_SERVICE(counter_service);
MINDSTACK_WEB_REGISTER_HELPER(view_helper);

// 获取
auto service = MINDSTACK_WEB_GET_SERVICE(counter_service);
auto helper = MINDSTACK_WEB_GET_HELPER(view_helper);

int n = service->next();
std::string text = helper->format_name("alice");
```

#### 2.5 参数校验

```cpp
MINDSTACK_WEB_DEFINE_HANDLER(update)
{
    static const json_type schema = json_type::parse(R"({
        "type": "object",
        "required": ["id", "name"],
        "properties": {
            "id": { "type": "string" },
            "name": { "type": "string" }
        }
    })");

    if ( !ctx.validate(schema) ) {
        return; // validate 已返回 400 和错误详情
    }

    ctx.set_json_body(json_type{{"ok", true}});
}
```

#### 2.6 模板与静态文件

- `ctx.render("home.tpl", data)` 读取 `app/view/home.tpl`，使用 Mustache 语法，例如 `{{name}}`。
- 未匹配到路由时，如果 `web.static_path_prefix` 下存在对应文件则直接返回，带 MIME 类型和路径穿越保护。
- 静态文件也不存在时返回 `web.not_found_page` 文件内容；未配置时返回 JSON `{"error":"not found"}`。
- 中间件和处理器抛出的未捕获异常会被 application 捕获，返回 500：
  `{"error":"internal server error"}`。

---

### 3. 线程池 worker

头文件：

```cpp
#include "mindstack/core/worker/worker.hpp"
```

配置：

```json
{
    "worker": {
        "worker_thread_num": 4
    }
}
```

`worker_thread_num` 必须是正整数，缺省时线程池为 1 个线程。

使用：

```cpp
// 投递任务到 worker 线程池，任务内部异常会被捕获并写入 root 日志
MINDSTACK_WORKER_WORKERS().post([](){
    // 执行后台任务
});

// 生命周期
MINDSTACK_WORKER_WORKERS().load_config_from_json(config);
MINDSTACK_WORKER_WORKERS().start();

MINDSTACK_WORKER_WORKERS().stop();
```

注意：

- worker 池同时承载 HTTP 路由处理和 schedule 到期任务，不要在任务里做长时间阻塞操作。
- 在 worker 任务内调用 `MINDSTACK_WORKER_WORKERS().post` 是线程安全的。

---

### 4. 定时任务 schedule

头文件：

```cpp
#include "mindstack/core/schedule/schedule.hpp"
```

配置：

```json
{
    "schedule": {
        "enable": true
    }
}
```

只有 `enable` 为 `true` 才会启动 schedule 线程；`enable` 缺失或非布尔值按 `false` 处理。

定义和注册任务：

```cpp
// 定义任务对象
MINDSTACK_SCHEDULE_DEFINE(cleanup_task)
{
    MINDSTACK_LOG_INFO("business") << "cleanup task running";
    // 实际执行在 worker 线程池中
}

// 延迟执行：注册后 delay_ms 毫秒执行
MINDSTACK_SCHEDULE_REGISTER_DELAY(5000, cleanup_task);

// cron 定时：支持 6 段（秒 分 时 日 月 周）或 5 段（自动补秒为 0）
MINDSTACK_SCHEDULE_REGISTER_CRON("0 */15 * * * *", cleanup_task);
MINDSTACK_SCHEDULE_REGISTER_CRON("0 3 * * *", cleanup_task); // 每天 03:00:00
```

说明：

- 任务只执行一次后不会自动重复；需要周期执行请使用 cron（cron 会在每次到期后重新计算下一次时间）。
- 到期任务通过 `MINDSTACK_WORKER_WORKERS().post(...)` 投递到 worker 池，如果上一次任务还没执行完，下一次到期仍会继续投递。
- `cron` 表达式非法会在注册时抛出 `std::runtime_error`。

---

### 5. HTTP 服务端与客户端 network

头文件：

```cpp
#include "mindstack/core/network/network.hpp"
```

配置：

```json
{
    "network": {
        "net_thread_num": 2,
        "http": {
            "ip": "0.0.0.0",
            "port": 5000,
            "header_limit": 8192,
            "body_limit": 65536
        }
    }
}
```

- `net_thread_num`：IO 线程数，正整数。
- `http.ip` / `http.port`：监听地址与端口（必填，端口范围 1..65535）。
- `http.header_limit` / `http.body_limit`：请求头/请求体大小限制，默认 8192 / 65536。

服务端生命周期：

```cpp
MINDSTACK_NETWORK_SERVER().load_config_from_json(config);
MINDSTACK_NETWORK_SERVER().start();
// ...
MINDSTACK_NETWORK_SERVER().stop();
```

客户端使用：

```cpp
auto client = MINDSTACK_NETWORK_CREATE_CLIENT("http://127.0.0.1:5000");

// GET
request_type request;
request.set_method(method_type::get);
request.set_target("/users/1");

response_type response;

if ( !client->call(request, response, 2000) ) {
    // 返回 false 表示网络错误/超时，response 会被重置
    return;
}

status_type status = response.get_status();
auto iter = response.get_field("Content-Type");
std::string content_type =
    iter != response.field_end() ? iter->second : "";

const lcy::bytra::flat_buffer& buffer = response.body_container();
std::string body(static_cast<const char*>(buffer.data()), buffer.size());
```

POST JSON 示例：

```cpp
request_type request;
request.set_method(method_type::post);
request.set_target("/echo");
request.set_field("Content-Type", "application/json");
request.set_field("X-Test", "hello");

std::string payload = R"({"id":7})";
lcy::bytra::flat_buffer& buffer = request.body_container();
buffer.clear();
auto view = buffer.prepare(payload.size());
std::memcpy(view.data(), payload.data(), payload.size());
buffer.commit(payload.size());

response_type response;
client->call(request, response, 2000);
```

说明：

- `call()` 是同步的，内部使用 `curl_easy`，运行在调用它的线程（通常是 worker），因此会阻塞当前 worker。
- `target` 可以是相对路径（拼接到 `base_url`），也可以是完整 `http://` / `https://` URL。
- `timeout_ms <= 0` 时不设置超时。

---

### 6. MySQL

头文件：

```cpp
#include "mindstack/core/db/mysql/mysql.hpp"
```

配置：

```json
{
    "db": {
        "mysql": {
            "enable": true,
            "host": "127.0.0.1",
            "port": 3306,
            "user": "root",
            "password": "",
            "database": "mindstack",
            "charset": "utf8mb4",
            "unix_socket": "",
            "connect_timeout": 5,
            "pool_size": 4
        }
    }
}
```

字段：

- `enable`：是否启用连接池，`false` 时 `start()` 不做任何事，`acquire()` 抛出 `db_error`。
- `port`：1..65535；`connect_timeout`：正整数（秒）；`pool_size`：正整数。
- `unix_socket` 可选，为空时使用 TCP。

生命周期：

```cpp
MINDSTACK_DB_MYSQL_POOL().load_config_from_json(config);
MINDSTACK_DB_MYSQL_POOL().start(); // 同步创建 pool_size 个连接
// ...
MINDSTACK_DB_MYSQL_POOL().stop();
```

借用连接（`shared_ptr` 析构时自动归还连接池）：

```cpp
auto conn = MINDSTACK_DB_MYSQL_POOL().acquire();
```

`acquire()` 在池满时会阻塞等待其他连接归还；连接被借出后如果池已停止或连接失效，归还时会被销毁而不是放回池中。

#### 6.1 普通查询

```cpp
auto conn = MINDSTACK_DB_MYSQL_POOL().acquire();

mysql::result res;
conn->query("SELECT id, name FROM users ORDER BY id LIMIT 10", res);

for ( auto iter = res.get_rows().begin(); iter != res.get_rows().end(); ++iter ) {
    const mysql::result::row_type& row = *iter;

    long long id = res.get_value(row, "id").as_int64();
    const std::string& name = res.get_value(row, "name").as_string();
}
```

`result` API：

- `empty()` / `get_row_count()` / `get_column_count()`
- `has_column(name)` / `find_column_index(name)`
- `get_columns()` / `get_rows()`
- `get_value(row, column_name)` / `get_value(row, index)`

`value` 类型与取值：

- 类型判断：`is_null()` / `is_signed_integer()` / `is_unsigned_integer()` / `is_real()` / `is_text()`
- 取值：`as_int64()` / `as_uint64()` / `as_double()` / `as_string()` / `to_string()`
- 类型不匹配会抛出 `db_error`；`DECIMAL` 等按字符串处理

#### 6.2 预处理语句

```cpp
auto conn = MINDSTACK_DB_MYSQL_POOL().acquire();

// 写操作
mysql::statement::sptr_type insert = conn->prepare(
    "INSERT INTO users(name, score, note) VALUES (?, ?, ?)");

insert->bind_string("alice").bind_double(95.5).bind_null();
insert->execute();

unsigned long long new_id = insert->get_insert_id();
unsigned long long affected = insert->get_affected_rows();

// 查询
mysql::statement::sptr_type select = conn->prepare(
    "SELECT id, name FROM users WHERE id >= ?");

select->bind_int(0);

mysql::result res;
select->execute_query(res);
```

支持绑定方法：`bind_null()`、`bind_int(long long)`、`bind_uint(unsigned long long)`、`bind_double(double)`、`bind_string(std::string)`，支持链式调用；绑定参数数量与占位符数量不一致会在执行时抛出 `db_error`。

#### 6.3 事务

```cpp
auto conn = MINDSTACK_DB_MYSQL_POOL().acquire();

conn->begin_transaction();

try {
    conn->execute("UPDATE account SET balance = balance - 100 WHERE id = 1");
    conn->execute("UPDATE account SET balance = balance + 100 WHERE id = 2");
    conn->commit();
} catch ( ... ) {
    conn->rollback();
    throw;
}
```

#### 6.4 错误处理

所有数据库异常都是 `mindstack::db::mysql::db_error`（继承 `std::runtime_error`）：

```cpp
try {
    // ...
} catch ( const mindstack::db::mysql::db_error& e ) {
    unsigned int code = e.get_code();
    const std::string& sqlstate = e.get_sqlstate();
    // e.what()
}
```

---

### 7. Redis

头文件：

```cpp
#include "mindstack/core/db/redis/redis.hpp"
```

配置：

```json
{
    "db": {
        "redis": {
            "enable": true,
            "host": "127.0.0.1",
            "port": 6379,
            "username": "",
            "password": "",
            "database": 0,
            "connect_timeout": 5,
            "timeout": 5,
            "pool_size": 4
        }
    }
}
```

字段：

- `enable`：是否启用。
- `port`：1..65535；`database`：非负整数；`connect_timeout`：正整数；`timeout`：非负整数（秒，0 表示不设置命令超时）；`pool_size`：正整数。

生命周期与借用连接：

```cpp
MINDSTACK_DB_REDIS_POOL().load_config_from_json(config);
MINDSTACK_DB_REDIS_POOL().start();

auto conn = MINDSTACK_DB_REDIS_POOL().acquire();
```

命令调用：

```cpp
redis::value reply;

conn->command({"SET", "name", "alice"}, reply);
conn->command({"GET", "name"}, reply);

if ( reply.is_string() ) {
    std::string name = reply.as_string();
}

conn->command({"INCR", "counter"}, reply);
long long counter = reply.as_int64();

conn->command({"RPUSH", "list", "a", "b", "c"}, reply);
conn->command({"LRANGE", "list", "0", "-1"}, reply);

if ( reply.is_array() ) {
    for ( std::size_t i = 0; i < reply.get_element_count(); ++i ) {
        std::string item = reply.get_element(i).as_string();
    }
}
```

二进制安全参数：

```cpp
std::string binary("a\0b", 3);
std::list<std::string> args;
args.push_back("SET");
args.push_back("binary");
args.push_back(binary);
conn->command(args, reply);
```

`value` 类型：`is_null()` / `is_string()` / `is_status()` / `is_integer()` / `is_real()` / `is_boolean()` / `is_array()`，对应 `as_int64()` / `as_double()` / `as_bool()` / `as_string()` / `get_element_count()` / `get_elements()` / `get_element(index)` / `to_string()`。

错误统一抛出 `mindstack::db::redis::db_error`，包含 `get_code()`（部分自定义错误码为 0）。

---

### 8. 内置中间件 init

头文件：

```cpp
#include "mindstack/core/init/init.hpp"
```

```cpp
mindstack::init::load_core_middlewares();
```

会依次注册：

1. `server_message_middleware`：添加 `Server`、`X-Server`、`X-Server-Version`、`X-Powered-By` 响应头。
2. `access_middleware`：记录访问日志到 logger `"access"`，包含客户端地址、方法、目标、协议版本、状态码、耗时。
3. `cors_middleware`：读取 `web.cors` 配置处理跨域请求。

CORS 配置字段：

| 字段 | 说明 |
| --- | --- |
| `enable` | 是否开启，默认 `false` |
| `allow_origins` | 允许的来源数组或字符串，支持 `*` |
| `allow_methods` | 允许的方法，支持 `*`；预检请求会校验 `Access-Control-Request-Method` |
| `allow_headers` | 允许的请求头，支持 `*` |
| `expose_headers` | 暴露给浏览器的响应头 |
| `allow_credentials` | 是否允许携带凭证；为 `true` 时不会返回 `*` |
| `max_age` | 预检缓存秒数，默认 `600` |

---

### 9. 工具 util

#### 字符串 [core/util/string.hpp](core/util/string.hpp)

```cpp
mindstack::util::trim("  abc\t\r\n");           // "abc"
mindstack::util::lowercase("AbC1");             // "abc1"
mindstack::util::starts_with("abcdef", "abc");  // true
mindstack::util::equals_ignore_case("Content-Type", "content-type"); // true
```

#### JSON 与配置校验 [core/util/json.hpp](core/util/json.hpp)

```cpp
// 文件读写与解析
mindstack::json_type value;
std::string error;

if ( !mindstack::util::load_json_file("config/config.default.json", value, &error) ) {
    std::cerr << error << std::endl;
}

bool ok = mindstack::util::json_cast(R"({"a":1})", value);

// 递归合并：对象递归合并，数组和标量直接覆盖
mindstack::util::merge_json(config, overlay);

// 配置字段校验
std::string context = "my_module::load_config_from_json";
mindstack::util::require_object(config, context);
const mindstack::json_type* section = mindstack::util::find_object(config, "my_module", context);
if ( section ) {
    std::string host = mindstack::util::get_string(*section, "host", "127.0.0.1", context);
    long long port = mindstack::util::get_integer_in_range(*section, "port", 8080, 1, 65535, context);
    const mindstack::json_type& items = mindstack::util::require_array(*section, "items", context);
}
```

可用函数：`require_object` / `find_object` / `require_array` / `require_string` / `get_string` / `require_bool` / `get_bool` / `require_integer` / `get_integer` / `check_integer_range` / `require_integer_in_range` / `get_integer_in_range`。

#### 路径 [core/util/path.hpp](core/util/path.hpp)

```cpp
mindstack::util::current_work_dir();                   // 当前工作目录
mindstack::util::executable_dir();                     // 可执行文件目录
mindstack::util::parent_path("/a/b/c.log");            // "/a/b"
mindstack::util::is_readable("config/config.default.json");
mindstack::util::is_safe_relative_path("a/b.txt");     // true
mindstack::util::is_safe_relative_path("../a.txt");    // false
mindstack::util::find_project_root(cwd, exe_dir);      // 查找含 config/config.default.json 的根目录
```

#### 线程名 [core/util/thread_name.hpp](core/util/thread_name.hpp)

```cpp
mindstack::util::set_thread_name("worker");
```

---

## 业务层 app 示例

app 目录按职责拆分，main 在启动前依次加载：

```cpp
mindstack::app::load_app_service();
mindstack::app::load_app_controller();
mindstack::app::load_app_helper();
mindstack::app::load_app_middleware();
mindstack::app::load_app_schedule();
```

对应文件：

- [app/controller/controllers/home.hpp](app/controller/controllers/home.hpp)：控制器实现，`index` 渲染 `app/view/home.tpl`，`healthz` 返回健康检查文本。
- [app/controller/controller_interface.hpp](app/controller/controller_interface.hpp)：注册路由。
- [app/middleware/middleware_interface.hpp](app/middleware/middleware_interface.hpp)：注册全局中间件。
- [app/service/service_interface.hpp](app/service/service_interface.hpp)：注册服务。
- [app/helper/helper_interface.hpp](app/helper/helper_interface.hpp)：注册助手。
- [app/schedule/schedule_interface.hpp](app/schedule/schedule_interface.hpp)：注册延迟/cron 任务。

新增业务组件时，在对应目录添加实现文件，然后在 `load_app_*` 中注册即可。

---

## 测试说明

测试位于 `test/`：

- `test/coverage/core/`：核心模块覆盖率测试（log、json、web、schedule、db_mysql、db_redis）。
- `test/smoke/core/`：集成冒烟测试（log、web、schedule、network、app、db_redis、db_mysql）。

运行方式：

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

其中 `network_smoke_test` 使用本地随机端口，`web_smoke_test`/`app_smoke_test` 使用项目自带模板和静态文件，`db_redis_smoke_test` 内置模拟 Redis 服务，`db_mysql_smoke_test` 需要可访问的 MySQL/MariaDB。
