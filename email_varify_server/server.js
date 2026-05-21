const grpc = require('@grpc/grpc-js');
const { v4: uuidv4 } = require('uuid');

const message_proto = require('./proto');
const emailModule = require('./email');
const const_module = require('./const');
const config_module = require('./config');
const redis_module = require('./redis');

/** 验证码在 Redis 中的 TTL（秒），600 表示 10 分钟内可复用 */
const VERIFY_CODE_TTL_SEC = 600;

function generateVerifyCode() {
  let uniqueId = uuidv4().replace(/-/g, '');
  if (uniqueId.length > 4) {
    uniqueId = uniqueId.substring(0, 4);
  }
  return uniqueId;
}

async function GetVarifyCode(call, callback) {
  console.log('email is ', call.request.email);
  if (process.env.VARIFY_MOCK === '1') {
    const code = '123456';
    const redisKey = const_module.code_prefix + call.request.email;
    try {
      await redis_module.SetRedisExpire(redisKey, code, VERIFY_CODE_TTL_SEC);
    } catch (e) {
      console.log('[MOCK] Redis set failed:', e);
      callback(null, {
        email: call.request.email,
        error: const_module.Errors.RedisErr,
      });
      return;
    }
    console.log('[MOCK] code =', code, 'stored in Redis');
    callback(null, {
      email: call.request.email,
      error: const_module.Errors.Success,
      code,
    });
    return;
  }

  try {
    const redisKey = const_module.code_prefix + call.request.email;
    let query_res = await redis_module.GetRedis(redisKey);
    console.log('query_res is ', query_res);

    let uniqueId = query_res;
    if (query_res == null) {
      uniqueId = generateVerifyCode();
      const bres = await redis_module.SetRedisExpire(
        redisKey,
        uniqueId,
        VERIFY_CODE_TTL_SEC
      );
      if (!bres) {
        callback(null, {
          email: call.request.email,
          error: const_module.Errors.RedisErr,
        });
        return;
      }
    }

    console.log('uniqueId is ', uniqueId);
    const text_str = '您的验证码为' + uniqueId + '请三分钟内完成注册';
    const mailOptions = {
      from: config_module.email_user,
      to: call.request.email,
      subject: '验证码',
      text: text_str,
    };

    await emailModule.SendMail(mailOptions);
    console.log('send mail ok');

    callback(null, {
      email: call.request.email,
      error: const_module.Errors.Success,
      code: uniqueId,
    });
  } catch (error) {
    console.log('catch error is ', error);
    callback(null, {
      email: call.request.email,
      error: const_module.Errors.Exception,
    });
  }
}

function main() {
  const server = new grpc.Server();
  server.addService(message_proto.VarifyService.service, { GetVarifyCode });
  server.bindAsync(
    '0.0.0.0:50051',
    grpc.ServerCredentials.createInsecure(),
    (err) => {
      if (err) {
        console.error('grpc bind failed:', err);
        process.exit(1);
      }
      server.start();
      console.log('grpc server started on 0.0.0.0:50051');
    }
  );
}

main();
