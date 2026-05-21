#!/usr/bin/env bash
# Native MySQL on Ubuntu/WSL (port 3306) when Docker is unavailable
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SQL_INIT="${ROOT}/gate_server/sql/init_llfc.sql"
ROOT_PASSWORD="${MYSQL_ROOT_PASSWORD:-123456}"

if ! command -v mysql >/dev/null 2>&1; then
  echo "==> Installing mysql-server"
  sudo DEBIAN_FRONTEND=noninteractive apt-get install -y mysql-server
fi

sudo service mysql start || service mysql start

mysql -uroot -e "SELECT 1" >/dev/null 2>&1 || true
mysql -uroot -e \
  "ALTER USER 'root'@'localhost' IDENTIFIED WITH mysql_native_password BY '${ROOT_PASSWORD}'; FLUSH PRIVILEGES;" 2>/dev/null || true

mysql -uroot -p"${ROOT_PASSWORD}" < "${SQL_INIT}"

echo "MySQL ready: 127.0.0.1:3306 user=root password=${ROOT_PASSWORD} schema=llfc"
