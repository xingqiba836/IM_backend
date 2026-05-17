const grpc = require('@grpc/grpc-js');
const { v4: uuidv4 } = require('uuid');

const message_proto = require('./proto');
const emailModule = require('./email');
const const_module = require('./const');
const config_module = require('./config');

async function GetVarifyCode(call, callback) {
  console.log('email is ', call.request.email);
  if (process.env.VARIFY_MOCK === '1') {
    const code = '123456';
    console.log('[MOCK] skip SMTP, code =', code);
    callback(null, {
      email: call.request.email,
      error: const_module.Errors.Success,
      code,
    });
    return;
  }
  try {
    const uniqueId = uuidv4().slice(0, 6);
    console.log('uniqueId is ', uniqueId);
    const text_str = '您的验证码为' + uniqueId + '请三分钟内完成注册';
    const mailOptions = {
      from: config_module.email_user,
      to: call.request.email,
      subject: '验证码',
      text: text_str,
    };

    await emailModule.SendMail(mailOptions);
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
