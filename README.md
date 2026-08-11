# IM_backend

即时通讯后端：HTTP 网关（C++/Boost）+ 状态服务 + TCP 聊天服务 + 邮箱验证码 gRPC 服务（Node.js）。

## 目录

| 目录 | 说明 |
|------|------|
| `gate_server/` | GateServer：对外 HTTP（注册/登录/验证码），对内 gRPC 客户端 |
| `status_server/` | StatusServer：分配 ChatServer 地址，签发/校验 token（gRPC） |
| `chat_server/` | ChatServer：TCP 长连接，登录 token 验证与消息处理 |
| `email_varify_server/` | VarifyServer：发邮箱验证码（gRPC） |

启动顺序：**Redis** → **MySQL** → **`email_varify_server`** → **`status_server`** → **`gate_server`** → **`chat_server`**（可再起第二实例用 `config.chatserver2.ini`）。

### 当前后端能力（概览）

- HTTP：注册 / 验证码 / 重置密码 / 登录  
- StatusServer：签发 token（写入 Redis）、按 `LOGIN_COUNT` 负载均衡分配 ChatServer  
- ChatServer TCP：登录验 token、搜索用户、好友申请/认证、文字消息（含跨服 gRPC 通知）  
- ChatServer gRPC：`NotifyAddFriend` / `NotifyAuthFriend` / `NotifyTextChatMsg`  

消息号见 `chat_server/src/protocol.h`（1005–1017）。

---

## 一、环境准备（WSL / Ubuntu 22.04）

### 1. C++ 依赖（GateServer）

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake \
  libboost-all-dev libjsoncpp-dev \
  libgrpc++-dev libgrpc-dev protobuf-compiler-grpc \
  libgtest-dev libhiredis-dev redis-server pkg-config
```

或使用脚本：

```bash
cd gate_server
./scripts/install_grpc.sh
```

### 2. Node.js（email_varify_server）

需 **WSL 内的 Linux 版 Node**（不要用 `/mnt/e/` 下的 Windows npm）。

```bash
# 方式 A：apt
sudo apt install -y nodejs npm

# 方式 B：官方二进制（网络慢时可改用 npmmirror）
curl -fL https://npmmirror.com/mirrors/node/v20.11.0/node-v20.11.0-linux-x64.tar.xz -o /tmp/node.tar.xz
sudo tar -xJf /tmp/node.tar.xz -C /usr/local --strip-components=1
```

确认：

```bash
which node    # 应为 /usr/bin/node 或 /usr/local/bin/node
node -v
npm -v
```

---

## 二、编译 GateServer

```bash
cd gate_server
mkdir -p build && cd build
cmake ..
cmake --build . -j$(nproc)
```

生成可执行文件：

- `build/GateServer` — HTTP 网关
- `build/unit_tests` — 单元测试

`config.ini` 会在构建时复制到 `build/config.ini`。

### 配置 `gate_server/config.ini`

```ini
[GateServer]
Port = 8080

[VarifyServer]
Host = 127.0.0.1
Port = 50051
```

---

## 三、安装并配置 email_varify_server

```bash
cd email_varify_server
npm config set registry https://registry.npmmirror.com   # 可选，国内加速
npm install

cp config.json.example config.json
# 编辑 config.json，填入 163 邮箱与 SMTP 授权码
```

`config.json` 示例：

```json
{
  "email": {
    "user": "your_email@163.com",
    "pass": "your_smtp_authorization_code"
  }
}
```

163 邮箱需在设置中开启 SMTP，并使用**授权码**（不是登录密码）。

---

## 四、启动服务

需要 **两个终端**。

### 终端 1：验证码 gRPC 服务（必须先启动）

```bash
cd email_varify_server
```

**开发 / 测试（不发真实邮件）：**

```bash
VARIFY_MOCK=1 npm run serve
# 或
VARIFY_MOCK=1 node server.js
```

**正式发邮件：**

```bash
npm run serve
```

看到 `grpc server started on 0.0.0.0:50051` 即成功。

### 终端 2：HTTP 网关

```bash
cd gate_server/build
./GateServer
```

看到 `GateServer started on 0.0.0.0:8080` 即成功。

### 终端 3：状态服务（登录前需启动）

```bash
cd status_server
mkdir -p build && cd build
cmake .. && cmake --build . -j$(nproc)
./StatusServer
```

### 终端 4：聊天 TCP 服务

```bash
cd chat_server
mkdir -p build && cd build
cmake .. && cmake --build . -j$(nproc)
./ChatServer
```

默认监听 `8090`（与 `status_server/config.ini` 中 `ChatServer1.Port` 一致）。

### 登录链路（简要）

1. 客户端 `POST /user_login` → GateServer 验密码 → StatusServer 签发 token 并返回 ChatServer 地址  
2. 客户端 TCP 连接 ChatServer，发送 `MSG_CHAT_LOGIN(1005)` `{uid, token}`  
3. ChatServer 调 StatusServer `Login` 校验 token，查用户信息，回 `MSG_CHAT_LOGIN_RSP(1006)`  

---

## 五、接口测试

```bash
# GET
curl "http://127.0.0.1:8080/get_test"
curl "http://127.0.0.1:8080/get_test?key1=value1&key2=value2"

# POST 获取验证码（需终端 1 已启动）
curl -X POST http://127.0.0.1:8080/get_varifycode \
  -H "Content-Type: application/json" \
  -d '{"email":"test@example.com"}'
```

成功时 JSON 中 `error` 为 `0`；VarifyServer 未启动时多为 `error: 1002`（RPC 失败）。

---

## 六、单元测试与回归

跑 gRPC 相关测试前，需先启动验证码服务（可用 MOCK）：

```bash
# 终端 A
cd email_varify_server
VARIFY_MOCK=1 node server.js
```

```bash
# 终端 B
cd gate_server/build
./unit_tests
# 或
ctest --output-on-failure
```

一键回归（编译 + 启 MOCK 服务 + 测试 + HTTP 冒烟）：

```bash
cd gate_server
./scripts/regression.sh
```

---

## 七、停止服务

```bash
# 在各自终端 Ctrl+C，或
pkill -f "node server.js"
pkill GateServer
pkill StatusServer
pkill ChatServer
```

---

更细的说明见各子目录 `README.md`。
