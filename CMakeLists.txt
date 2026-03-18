cmake_minimum_required(VERSION 3.23)

project(tcp_cpp)

add_executable(hello_tcp)
target_sources(hello_tcp
  PRIVATE
    src/main.cpp
)
