cmake_minimum_required(VERSION 3.23)

project(tcp_cpp)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra)

add_library(common)
target_sources(common
  PRIVATE
    src/common.cpp

  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      src
    FILES
      src/common.h
)

add_executable(tcp_server)
target_sources(tcp_server
  PRIVATE
    src/server.cpp
)
target_link_libraries(tcp_server
  PRIVATE
    common
)

add_executable(tcp_cli)
target_sources(tcp_cli
  PRIVATE
    src/client.cpp
)
target_link_libraries(tcp_cli
  PRIVATE
    common
)