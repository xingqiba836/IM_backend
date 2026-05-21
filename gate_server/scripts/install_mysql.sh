#!/usr/bin/env bash
# Docker MySQL 8.0 on port 3308 (matches config.ini when using Docker)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
MYSQL_ROOT="${ROOT}/mysql"
CONFIG_DIR="${MYSQL_ROOT}/config"
DATA_DIR="${MYSQL_ROOT}/data"
LOGS_DIR="${MYSQL_ROOT}/logs"
SQL_INIT="${ROOT}/gate_server/sql/init_llfc.sql"
CONTAINER_NAME="llfcmysql"
HOST_PORT=3308
ROOT_PASSWORD="${MYSQL_ROOT_PASSWORD:-123456}"

pick_docker() {
  if [[ -n "${DOCKER:-}" ]] && "${DOCKER}" version >/dev/null 2>&1; then
    return 0
  fi
  if docker version >/dev/null 2>&1; then
    DOCKER=docker
    return 0
  fi
  local win_docker="/mnt/c/Program Files/Docker/Docker/resources/bin/docker.exe"
  if [[ -x "${win_docker}" ]] && "${win_docker}" version >/dev/null 2>&1; then
    DOCKER="${win_docker}"
    return 0
  fi
  echo "Docker not available. Enable WSL integration in Docker Desktop or install docker." >&2
  exit 1
}
pick_docker

mkdir -p "${CONFIG_DIR}" "${DATA_DIR}" "${LOGS_DIR}"

if ! "${DOCKER}" image inspect mysql:8.0 >/dev/null 2>&1; then
  echo "==> Pull mysql:8.0"
  "${DOCKER}" pull mysql:8.0
fi

if ! [[ -f "${CONFIG_DIR}/my.cnf" ]]; then
  echo "==> Bootstrap my.cnf from temporary container"
  "${DOCKER}" rm -f mysqltest 2>/dev/null || true
  "${DOCKER}" run --name mysqltest -d mysql:8.0
  "${DOCKER}" cp mysqltest:/etc/mysql/my.cnf "${CONFIG_DIR}/my.cnf"
  "${DOCKER}" rm -f mysqltest
fi

"${DOCKER}" rm -f "${CONTAINER_NAME}" 2>/dev/null || true

echo "==> Start ${CONTAINER_NAME} (host ${HOST_PORT} -> 3306)"
"${DOCKER}" run --restart=on-failure:3 -d \
  -v "${CONFIG_DIR}/my.cnf:/etc/mysql/my.cnf" \
  -v "${DATA_DIR}/:/var/lib/mysql" \
  -v "${LOGS_DIR}:/logs" \
  -p "${HOST_PORT}:3306" \
  --name "${CONTAINER_NAME}" \
  -e MYSQL_ROOT_PASSWORD="${ROOT_PASSWORD}" \
  mysql:8.0

echo "==> Wait for MySQL to accept connections"
for i in $(seq 1 60); do
  if "${DOCKER}" exec "${CONTAINER_NAME}" mysqladmin ping -uroot -p"${ROOT_PASSWORD}" --silent 2>/dev/null; then
    break
  fi
  sleep 2
  if [[ "$i" -eq 60 ]]; then
    echo "MySQL did not become ready in time" >&2
    exit 1
  fi
done

echo "==> Apply schema and reg_user procedure"
"${DOCKER}" exec -i "${CONTAINER_NAME}" mysql -uroot -p"${ROOT_PASSWORD}" < "${SQL_INIT}"

echo "==> Allow remote root (optional, for Navicat)"
"${DOCKER}" exec "${CONTAINER_NAME}" mysql -uroot -p"${ROOT_PASSWORD}" -e \
  "ALTER USER 'root'@'%' IDENTIFIED WITH mysql_native_password BY '${ROOT_PASSWORD}'; FLUSH PRIVILEGES;" 2>/dev/null || true

echo ""
echo "MySQL ready:"
echo "  Host: 127.0.0.1  Port: ${HOST_PORT}  User: root  Password: ${ROOT_PASSWORD}  Schema: llfc"
echo "  Container: ${CONTAINER_NAME}"
