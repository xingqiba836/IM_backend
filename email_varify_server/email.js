const nodemailer = require('nodemailer');
const config_module = require('./config');

const transport = nodemailer.createTransport({
  host: config_module.email_host,
  port: config_module.email_port,
  secure: true,
  auth: {
    user: config_module.email_user,
    pass: config_module.email_pass,
  },
});

function SendMail(mailOptions_) {
  return new Promise((resolve, reject) => {
    transport.sendMail(mailOptions_, (error, info) => {
      if (error) {
        console.log(error);
        reject(error);
      } else {
        console.log('邮件已成功发送：' + info.response);
        resolve(info.response);
      }
    });
  });
}

module.exports.SendMail = SendMail;
