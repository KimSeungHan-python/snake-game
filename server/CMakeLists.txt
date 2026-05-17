cmake_minimum_required(VERSION 3.10)
project(SnakeGameServer)

set(CMAKE_CXX_STANDARD 17)

# Include local headers (nlohmann/json)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

find_package(Boost REQUIRED COMPONENTS system thread)

add_executable(snake_server main.cpp)
target_link_libraries(snake_server PRIVATE Boost::system Boost::thread)
