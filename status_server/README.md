# StatusServer

gRPC 状态服务：为登录用户分配聊天服务器地址与 token。

## 配置

`config.ini`（构建时复制到 `build/`）：

```ini
[StatusServer]
Host = 0.0.0.0
Port = 50052

[ChatServer1]
Host = 127.0.0.1
Port = 8090

[ChatServer2]
Host = 127.0.0.1
Port = 8091
```

`GetChatServer` 在配置的聊天服务器列表中轮询返回 `host`、`port`，并生成 UUID 作为 `token`。

## 编译与运行

```bash
cd status_server
mkdir -p build && cd build
cmake .. && cmake --build .
./StatusServer
```

GateServer 通过 gRPC 调用本服务（`config.ini` 中 `[StatusServer]` 段）。

## 接口

- gRPC `StatusService.GetChatServer(uid)` → `{ error, host, port, token }`
