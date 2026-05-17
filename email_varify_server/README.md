# email_varify_server（day08）

Node.js 实现的验证码 gRPC 服务，对应课程：[nodejs实现邮箱认证服务](https://gitbookcpp.llfc.club/sections/cpp/project/day08.html)。

GateServer 通过 gRPC 调用本服务，向用户邮箱发送验证码。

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
    "pass": "your_smtp_authorization_code"
  }
}
```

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
| `server.js` | gRPC `GetVarifyCode` 实现 |
| `const.js` | 错误码常量 |
