# GateServer（WSL / Linux）

项目位于 `chat_backend/gate_server/`。

对应课程：[day03 boost](https://gitbookcpp.llfc.club/sections/cpp/project/day03.html) · [day04 HTTP](https://gitbookcpp.llfc.club/sections/cpp/project/day04.html) · [day05 POST/JSON](https://gitbookcpp.llfc.club/sections/cpp/project/day05.html) · [day06 编译 gRPC](https://gitbookcpp.llfc.club/sections/cpp/project/day06.html) · [day07 配置 gRPC](https://gitbookcpp.llfc.club/sections/cpp/project/day07.html)

## 已安装依赖

| 组件 | 版本 | 说明 |
|------|------|------|
| Boost | 1.74.0 | `libboost-all-dev` |
| jsoncpp | 1.9.5 | `libjsoncpp-dev` |
| gRPC | 1.30.2 | `libgrpc++-dev` `protobuf-compiler-grpc`（WSL apt，等价 day06 编译产物） |
| 编译器 | g++ 11.4 | Ubuntu 22.04 |

### 安装 gRPC（day06 WSL 等价）

```bash
./scripts/install_grpc.sh          # apt 快速安装（推荐）
./scripts/install_grpc.sh --from-source   # 从 gitee 编译 v1.34.0（慢，与课程一致）
```

参考：[Linux 配置和使用 grpc](https://gitbookcpp.llfc.club/sections/cpp/distribute/asio27.html)

## 配置（day07）

`config.ini`（构建时复制到 `build/`）：

```ini
[GateServer]
Port = 8080
[VarifyServer]
Host = 127.0.0.1
Port = 50051
```

`ConfigMgr` 读取配置；`VerifyGrpcClient` 调用 `VarifyService::GetVarifyCode`。

## 编译与运行

```bash
cd /home/hexing/chat_backend/gate_server/build
cmake .. && cmake --build .

# 终端 1：验证码 gRPC 服务
./VarifyServer

# 终端 2：HTTP 网关
./GateServer
```

`proto/message.proto` 由 CMake 自动生成 `message.pb.*` / `message.grpc.pb.*`。

默认 HTTP：`http://127.0.0.1:8080`，测试接口：

- `GET /get_test` → `receive get_test req`
- `GET /get_test?key1=value1&key2=value2` → 返回解析后的查询参数
- `POST /get_varifycode`（JSON body）→ 验证码接口（[day05](https://gitbookcpp.llfc.club/sections/cpp/project/day05.html)）

```bash
curl -X POST http://127.0.0.1:8080/get_varifycode \
  -H "Content-Type: application/json" \
  -d '{"email":"test@example.com"}'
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
| `verify_code_post_test.cpp` | `POST /get_varifycode` + gRPC（需 VarifyServer） |

回归会先启动 `VarifyServer`，跑完 22 个用例后再做 HTTP 冒烟测试。

## 编译与测试（day03）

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
│   ├── VerifyGrpcClient.*   # gRPC 客户端（day07）
│   ├── ConfigMgr.*          # 配置管理
│   └── verify_server_main.cpp
├── tests/
└── scripts/
    ├── install_grpc.sh
    └── regression.sh
```

后续在 `gate_server/src/` 继续开发，改完跑 `./scripts/regression.sh` 回归。
