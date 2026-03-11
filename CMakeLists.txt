cmake_minimum_required(VERSION 3.20)
project(game-server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

cmake_policy(SET CMP0167 NEW)

find_package(Boost 1.80 REQUIRED)
find_package(nlohmann_json 3.11 REQUIRED)
find_package(Threads REQUIRED)

add_executable(game-server src/main.cpp)

target_include_directories(game-server PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_compile_definitions(game-server PRIVATE
    DEFAULT_WEB_ROOT="${CMAKE_SOURCE_DIR}/web"
)

target_link_libraries(game-server PRIVATE
    Boost::headers
    nlohmann_json::nlohmann_json
    Threads::Threads
)
