cmake_minimum_required(VERSION 3.16)
project(chat_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS system filesystem)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(Protobuf REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)
pkg_check_modules(GRPCPP REQUIRED grpc++)
pkg_check_modules(HIREDIS REQUIRED hiredis)

find_library(MYSQLCPPCONN_LIB mysqlcppconn REQUIRED)

set(GATE_SERVER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../gate_server)
set(GATE_SERVER_SRC ${GATE_SERVER_DIR}/src)

include(${GATE_SERVER_DIR}/cmake/GrpcProtobuf.cmake)
chat_backend_generate_grpc(${GATE_SERVER_DIR}/proto/message.proto GRPC_GEN_SRCS)

set(GRPC_GEN_INC ${CHAT_BACKEND_PROTO_GEN_DIR})

add_executable(ChatServer
    ${GRPC_GEN_SRCS}
    src/main.cpp
    src/CServer.cpp
    src/CSession.cpp
    src/LogicSystem.cpp
    src/UserMgr.cpp
    src/ChatGrpcClient.cpp
    src/ChatServiceImpl.cpp
    ${GATE_SERVER_SRC}/AsioIOServicePool.cpp
    ${GATE_SERVER_SRC}/ConfigMgr.cpp
    ${GATE_SERVER_SRC}/RedisMgr.cpp
    ${GATE_SERVER_SRC}/MysqlDao.cpp
    ${GATE_SERVER_SRC}/MysqlMgr.cpp
)

target_include_directories(ChatServer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GATE_SERVER_SRC}
    ${GRPC_GEN_INC}
    ${JSONCPP_INCLUDE_DIRS}
    ${HIREDIS_INCLUDE_DIRS}
)

target_link_libraries(ChatServer PRIVATE
    Boost::system
    Boost::filesystem
    Threads::Threads
    ${JSONCPP_LIBRARIES}
    ${GRPCPP_LIBRARIES}
    ${HIREDIS_LIBRARIES}
    ${MYSQLCPPCONN_LIB}
    ${Protobuf_LIBRARIES}
    protobuf
)

configure_file(${CMAKE_SOURCE_DIR}/config.ini ${CMAKE_CURRENT_BINARY_DIR}/config.ini COPYONLY)
configure_file(${CMAKE_SOURCE_DIR}/config.chatserver2.ini
               ${CMAKE_CURRENT_BINARY_DIR}/config.chatserver2.ini COPYONLY)
