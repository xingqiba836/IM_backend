cmake_minimum_required(VERSION 3.16)
project(chat_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GTest REQUIRED)
enable_testing()

find_package(Boost REQUIRED COMPONENTS system filesystem)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(Protobuf REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)
pkg_check_modules(GRPCPP REQUIRED grpc++)
pkg_check_modules(HIREDIS REQUIRED hiredis)

find_library(MYSQLCPPCONN_LIB mysqlcppconn REQUIRED)

include(cmake/GrpcProtobuf.cmake)
chat_backend_generate_grpc(${CMAKE_SOURCE_DIR}/proto/message.proto GRPC_GEN_SRCS)

set(GRPC_GEN_DIR ${CHAT_BACKEND_PROTO_GEN_DIR})
set(GRPC_GEN_INC ${GRPC_GEN_DIR})

set(COMMON_SOURCES
    ${GRPC_GEN_SRCS}
    src/AsioIOServicePool.cpp
    src/ConfigMgr.cpp
    src/VerifyGrpcClient.cpp
    src/StatusGrpcClient.cpp
    src/RedisMgr.cpp
    src/MysqlDao.cpp
    src/MysqlMgr.cpp
    src/url_util.cpp
    src/http_util.cpp
    src/const.cpp
)

set(GATESERVER_SOURCES
    ${COMMON_SOURCES}
    src/main.cpp
    src/CServer.cpp
    src/HttpConnection.cpp
    src/LogicSystem.cpp
)

set(UNIT_TEST_SOURCES
    tests/asio_pool_test.cpp
    tests/url_util_test.cpp
    tests/http_util_test.cpp
    tests/const_test.cpp
    tests/config_mgr_test.cpp
    tests/redis_mgr_test.cpp
    tests/logic_system_test.cpp
    tests/verify_code_post_test.cpp
    tests/user_register_test.cpp
    tests/reset_pwd_test.cpp
    tests/user_login_test.cpp
    ${COMMON_SOURCES}
    src/LogicSystem.cpp
    src/HttpConnection.cpp
)

add_executable(GateServer ${GATESERVER_SOURCES})
target_include_directories(GateServer PRIVATE ${CMAKE_SOURCE_DIR}/src ${GRPC_GEN_INC})
target_include_directories(GateServer PRIVATE ${JSONCPP_INCLUDE_DIRS} ${HIREDIS_INCLUDE_DIRS})
target_link_libraries(
    GateServer PRIVATE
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

add_executable(test_boost tests/test_boost.cpp)
target_include_directories(test_boost PRIVATE ${Boost_INCLUDE_DIRS})
target_link_libraries(test_boost PRIVATE ${Boost_LIBRARIES})

add_executable(test_jsoncpp tests/test_jsoncpp.cpp)
target_include_directories(test_jsoncpp PRIVATE ${JSONCPP_INCLUDE_DIRS})
target_link_libraries(test_jsoncpp PRIVATE ${JSONCPP_LIBRARIES})

add_executable(unit_tests ${UNIT_TEST_SOURCES})
target_include_directories(unit_tests PRIVATE ${CMAKE_SOURCE_DIR}/src ${GRPC_GEN_INC})
target_include_directories(unit_tests PRIVATE ${JSONCPP_INCLUDE_DIRS} ${HIREDIS_INCLUDE_DIRS})
target_link_libraries(
    unit_tests PRIVATE
    GTest::gtest_main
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

include(GoogleTest)
gtest_discover_tests(unit_tests)

configure_file(${CMAKE_SOURCE_DIR}/config.ini ${CMAKE_CURRENT_BINARY_DIR}/config.ini COPYONLY)

add_custom_target(copy_config ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/config.ini)
