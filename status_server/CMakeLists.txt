cmake_minimum_required(VERSION 3.16)
project(status_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS system filesystem)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(Protobuf REQUIRED)
pkg_check_modules(GRPCPP REQUIRED grpc++)

set(GATE_SERVER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../gate_server)
set(GATE_SERVER_SRC ${GATE_SERVER_DIR}/src)

include(${GATE_SERVER_DIR}/cmake/GrpcProtobuf.cmake)
chat_backend_generate_grpc(${GATE_SERVER_DIR}/proto/message.proto GRPC_GEN_SRCS)

set(GRPC_GEN_INC ${CHAT_BACKEND_PROTO_GEN_DIR})

add_executable(StatusServer
    ${GRPC_GEN_SRCS}
    ${GATE_SERVER_SRC}/ConfigMgr.cpp
    src/StatusServiceImpl.cpp
    src/main.cpp
)

target_include_directories(StatusServer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GATE_SERVER_SRC}
    ${GRPC_GEN_INC}
)

target_link_libraries(StatusServer PRIVATE
    Boost::system
    Boost::filesystem
    Threads::Threads
    ${GRPCPP_LIBRARIES}
    ${Protobuf_LIBRARIES}
    protobuf
)

configure_file(${CMAKE_SOURCE_DIR}/config.ini ${CMAKE_CURRENT_BINARY_DIR}/config.ini COPYONLY)
