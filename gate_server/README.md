# GateServer（WSL / Linux）

项目位于 `chat_backend/gate_server/`。

## 已安装依赖

| 组件 | 版本 | 说明 |
|------|------|------|
| Boost | 1.74.0 | `libboost-all-dev` |
| jsoncpp | 1.9.5 | `libjsoncpp-dev` |
| gRPC | 1.30.2 | `libgrpc++-dev` `protobuf-compiler-grpc`（WSL apt） |
| hiredis | 0.14.1 | `libhiredis-dev` |
| MySQL Connector/C++ | 1.1.12 | `libmysqlcppconn-dev` |
| Redis 服务 | 6.0.16 | `redis-server`，默认 `127.0.0.1:6379` |
| MySQL 服务 | 8.0 | `mysql-server` 或 Docker `im-mysql` |
| 编译器 | g++ 11.4 | Ubuntu 22.04 |

### 安装 Redis（WSL）

```bash
sudo apt install -y redis-server libhiredis-dev
sudo service redis-server start
redis-cli ping   # PONG
```

若使用 `6380` 端口与密码 `123456`，可用 Docker：

```bash
docker run -d --name im-redis -p 6380:6379 redis --requirepass "123456"
```

并修改 `config.ini` 中 `[Redis]` 的 `Port` / `Passwd`。

### 安装 gRPC（WSL）

```bash
./scripts/install_grpc.sh          # apt 快速安装（推荐）
./scripts/install_grpc.sh --from-source   # 从 gitee 编译 v1.34.0（较慢）
```

gRPC 安装说明见 `scripts/install_grpc.sh`。

## 配置

`config.ini`（构建时复制到 `build/`）：

```ini
[GateServer]
Port = 8080
[VarifyServer]
Host = 127.0.0.1
Port = 50051
[Mysql]
Host = 127.0.0.1
Port = 3306
User = root
Passwd = 123456
Schema = im_db
[Redis]
Host = 127.0.0.1
Port = 6379
Passwd =
```

### 安装 MySQL

**WSL / Ubuntu（本机 apt，端口 3306）：**

```bash
sudo apt install -y mysql-server libmysqlcppconn-dev
./scripts/install_mysql_apt.sh
```

**Docker（映射端口 3308，需先启动 Docker Desktop）：**

```bash
./scripts/install_mysql.sh
# 将 config.ini 中 [Mysql] Port 改为 3308
```

初始化脚本：`sql/init_db.sql`（库 `im_db`、`user` / `user_id` 表、存储过程 `reg_user`）。

`ConfigMgr::Inst()` 读取配置；`MysqlMgr` + `MysqlDao` + `MySqlPool` 调用 `reg_user`；`RedisMgr` 用 `email_varify_code_` + email 校验验证码（与 VarifyServer 一致）。

## 编译与运行

```bash
cd gate_server/build
cmake .. && cmake --build .

# 终端 1：验证码 gRPC 服务（Node，见 ../email_varify_server）
cd ../email_varify_server && npm run serve

# 终端 2：HTTP 网关
cd gate_server/build && ./GateServer
```

`proto/message.proto` 由 CMake 自动生成 `message.pb.*` / `message.grpc.pb.*`。

默认 HTTP：`http://127.0.0.1:8080`，测试接口：

- `GET /get_test` → `receive get_test req`
- `GET /get_test?key1=value1&key2=value2` → 返回解析后的查询参数
- `POST /get_varifycode`（JSON body）→ 获取邮箱验证码
- `POST /user_register`（JSON body）→ 用户注册
- `POST /reset_pwd`（JSON body）→ 重置密码
- `POST /user_login`（JSON body）→ 用户登录，返回聊天服务器 host/port/token

```bash
curl -X POST http://127.0.0.1:8080/get_varifycode \
  -H "Content-Type: application/json" \
  -d '{"email":"test@example.com"}'

# 先拿到验证码（响应 JSON 中的 code 字段，MOCK 模式同样为 6 位随机数字）
curl -X POST http://127.0.0.1:8080/get_varifycode \
  -H "Content-Type: application/json" \
  -d '{"email":"test@example.com"}'

curl -X POST http://127.0.0.1:8080/user_register \
  -H "Content-Type: application/json" \
  -d '{"user":"alice","email":"test@example.com","passwd":"pwd","confirm":"pwd","varifycode":"<上一步返回的code>"}'

curl -X POST http://127.0.0.1:8080/reset_pwd \
  -H "Content-Type: application/json" \
  -d '{"user":"alice","email":"test@example.com","passwd":"newpwd","varifycode":"<上一步返回的code>"}'
```

## 单元测试与回归（Google Test）

依赖：`sudo apt install libgtest-dev`（本机已装 1.11.0）。

**约定：每次改 `src/` 功能代码，同步补充/更新 `tests/`，并跑回归。**

```bash
# 一键回归：配置 + 全量编译 + ctest
./scripts/regression.sh

# 或手动
cd build
cmake .. && cmake --build . -j$(nproc)
ctest --output-on-failure
```

| 测试文件 | 覆盖 |
|----------|------|
| `url_util_test.cpp` | URL 编解码 |
| `http_util_test.cpp` | `RequestPath` 去查询串 |
| `const_test.cpp` | `ErrorCodes` |
| `config_mgr_test.cpp` | `config.ini` 读取 |
| `logic_system_test.cpp` | GET/POST 路由注册与查找 |
| `verify_code_post_test.cpp` | `POST /get_varifycode` + gRPC（需 Node 验证码服务） |
| `redis_mgr_test.cpp` | `RedisMgr` + 连接池（需本机 Redis） |

回归会先启动 `email_varify_server`（MOCK 模式），跑完用例后再做 HTTP 冒烟测试。

## 编译与测试

```bash
cd /home/hexing/chat_backend/gate_server/build
cmake .. && cmake --build .
echo "70" | ./test_boost
./test_jsoncpp
```

## 目录结构

```
gate_server/
├── proto/message.proto
├── config.ini
├── cmake/GrpcProtobuf.cmake
├── src/
│   ├── AsioIOServicePool.*  # IO 线程池
│   ├── VerifyGrpcClient.*   # gRPC 客户端 + 连接池
│   ├── RedisMgr.*           # Redis 客户端 + 连接池
│   ├── MysqlMgr.*           # MySQL 访问层
│   └── ConfigMgr.*          # 配置单例
├── tests/
└── scripts/
    ├── install_grpc.sh
    └── regression.sh
```

后续在 `gate_server/src/` 继续开发，改完跑 `./scripts/regression.sh` 回归。
