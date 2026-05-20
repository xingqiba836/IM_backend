#!/usr/bin/env bash
# day09: Redis server + hiredis (WSL/Ubuntu)
set -euo pipefail

sudo apt-get update
sudo DEBIAN_FRONTEND=noninteractive apt-get install -y redis-server libhiredis-dev
sudo service redis-server start

if redis-cli ping | grep -q PONG; then
  echo "Redis is running on 127.0.0.1:6379 (default, no password)"
else
  echo "Redis failed to start"
  exit 1
fi
