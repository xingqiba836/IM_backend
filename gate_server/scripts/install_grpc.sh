#!/usr/bin/env bash
# WSL/Linux gRPC setup (course day06 / Linux 文档)
# 快速方式：apt（推荐，与本项目 CMake 默认一致）
set -euo pipefail

if [[ "${1:-}" == "--from-source" ]]; then
    echo "==> Build gRPC v1.34.0 from gitee (slow, ~30+ min)"
  sudo apt-get update
  sudo apt-get install -y build-essential cmake git autoconf libtool pkg-config
  SRC="${HOME}/cppsoft/grpc"
  rm -rf "${SRC}"
  git clone -b v1.34.0 --depth 1 https://gitee.com/mirrors/grpc-framework.git "${SRC}"
  cd "${SRC}"
  git submodule update --init
  mkdir -p build && cd build
  cmake -DCMAKE_INSTALL_PREFIX=/usr/local ..
  cmake --build . -j"$(nproc)"
  sudo cmake --install .
  sudo ldconfig
  echo "Installed to /usr/local. You may need CMAKE_PREFIX_PATH=/usr/local for cmake."
  exit 0
fi

echo "==> Install gRPC via apt (Ubuntu 22.04)"
sudo apt-get update
sudo apt-get install -y \
  libgrpc++-dev \
  libgrpc-dev \
  protobuf-compiler-grpc \
  libprotobuf-dev \
  libgtest-dev \
  libjsoncpp-dev \
  libboost-all-dev

echo "Done. protoc=$(protoc --version), grpc_cpp_plugin=$(command -v grpc_cpp_plugin)"
