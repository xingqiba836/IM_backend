#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"
EMAIL_SERVER="${ROOT}/../email_varify_server"

mkdir -p "${BUILD}"
cd "${BUILD}"

echo "==> Configure"
cmake ..

echo "==> Build all targets"
cmake --build . -j"$(nproc)"

echo "==> Check Redis (day09)"
if ! redis-cli ping >/dev/null 2>&1; then
  echo "Redis is not running. Start with: sudo service redis-server start"
  exit 1
fi

VERIFY_PID=""
GATE_PID=""
cleanup() {
  for pid in "${GATE_PID}" "${VERIFY_PID}"; do
    if [[ -n "${pid}" ]] && kill -0 "${pid}" 2>/dev/null; then
      kill "${pid}" 2>/dev/null || true
      wait "${pid}" 2>/dev/null || true
    fi
  done
}
trap cleanup EXIT

echo "==> Install email_varify_server deps (if needed)"
if [[ ! -d "${EMAIL_SERVER}/node_modules" ]]; then
  (cd "${EMAIL_SERVER}" && npm install)
fi

echo "==> Start Node VarifyServer (day08, MOCK mode for CI)"
VARIFY_MOCK=1 npm run serve --prefix "${EMAIL_SERVER}" &
VERIFY_PID=$!
sleep 2

echo "==> Unit tests (ctest)"
ctest --output-on-failure

echo "==> Start GateServer for HTTP smoke test"
./GateServer &
GATE_PID=$!
sleep 1

curl -sf -X POST http://127.0.0.1:8080/get_varifycode \
  -H "Content-Type: application/json" \
  -d '{"email":"regression@example.com"}' | grep -q '"error" : 0'

echo "==> Regression passed"
