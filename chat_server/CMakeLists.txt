cmake_minimum_required(VERSION 3.16)
project(chat_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS system filesystem)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)

set(GATE_SERVER_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../gate_server/src)

add_executable(ChatServer
    src/main.cpp
    src/CServer.cpp
    src/CSession.cpp
    src/LogicSystem.cpp
    ${GATE_SERVER_SRC}/AsioIOServicePool.cpp
    ${GATE_SERVER_SRC}/ConfigMgr.cpp
)

target_include_directories(ChatServer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GATE_SERVER_SRC}
    ${JSONCPP_INCLUDE_DIRS}
)

target_link_libraries(ChatServer PRIVATE
    Boost::system
    Boost::filesystem
    Threads::Threads
    ${JSONCPP_LIBRARIES}
)

configure_file(${CMAKE_SOURCE_DIR}/config.ini ${CMAKE_CURRENT_BINARY_DIR}/config.ini COPYONLY)
