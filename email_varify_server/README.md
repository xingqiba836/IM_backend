# email_varify_server

Node.js 实现的验证码 gRPC 服务。GateServer 通过 gRPC 调用本服务；验证码写入 Redis（key=`email_varify_code_`+邮箱，默认 TTL 600 秒），有效期内重复请求复用同一验证码。

## 环境

- Node.js 16+（推荐 18+）
- 163 邮箱需开启 SMTP，并使用**授权码**（非登录密码）

## 配置

```bash
cp config.json.example config.json
# 编辑 config.json，填入自己的邮箱与授权码
```

```json
{
  "email": {
    "user": "your_email@163.com",
    "pass": "your_smtp_authorization_code",
    "host": "smtp.qq.com",
    "port": 465
  },
  "redis": {
    "host": "127.0.0.1",
    "port": 6379,
    "passwd": ""
  }
}
```

需先启动本机 Redis（与 `gate_server` 的 `[Redis]` 可共用同一实例）。

## 安装与运行

```bash
cd email_varify_server
npm install
npm run serve
```

默认监听 `0.0.0.0:50051`，与 `gate_server/config.ini` 中 `[VarifyServer]` 一致。

## 与 GateServer 联调

```bash
# 终端 1
cd email_varify_server && npm run serve

# 终端 2
cd gate_server/build && ./GateServer
```

```bash
curl -X POST http://127.0.0.1:8080/get_varifycode \
  -H "Content-Type: application/json" \
  -d '{"email":"your@example.com"}'
```

## 文件说明

| 文件 | 作用 |
|------|------|
| `message.proto` | gRPC 接口定义（与 gate_server 一致） |
| `proto.js` | 动态加载 proto |
| `config.js` / `config.json` | 邮箱账号配置 |
| `email.js` | nodemailer 发信 |
| `redis.js` | ioredis 封装 |
| `server.js` | gRPC `GetVarifyCode` 实现 |
| `const.js` | 错误码常量 |

## 错误码（gRPC / 经 GateServer 转 JSON `error`）

| 值 | 含义 |
|----|------|
| `0` | 成功 |
| `1` | Redis 写入失败 |
| `2` | 发信异常 |
