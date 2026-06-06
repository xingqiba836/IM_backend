const fs = require('fs');
const path = require('path');

const configPath = path.join(__dirname, 'config.json');
let config = {};
if (fs.existsSync(configPath)) {
  config = JSON.parse(fs.readFileSync(configPath, 'utf8'));
} else if (process.env.VARIFY_MOCK !== '1') {
  console.error(
    'Missing config.json. Copy config.json.example to config.json and set SMTP credentials, or set VARIFY_MOCK=1.'
  );
  process.exit(1);
}

const email_user = config.email?.user ?? '';
const email_pass = config.email?.pass ?? '';
const email_host = config.email?.host ?? 'smtp.qq.com';
const email_port = config.email?.port ?? 465;
const mysql_host = config.mysql?.host ?? '';
const mysql_port = config.mysql?.port ?? '';
const redis_host = config.redis?.host ?? '127.0.0.1';
const redis_port = config.redis?.port ?? 6379;
const redis_passwd = config.redis?.passwd ?? '';
const code_prefix = 'email_varify_code_';

module.exports = {
  email_pass,
  email_user,
  email_host,
  email_port,
  mysql_host,
  mysql_port,
  redis_host,
  redis_port,
  redis_passwd,
  code_prefix,
};
