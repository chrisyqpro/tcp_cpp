# tcp_cpp

Simple TCP echo server and client implemented with C++

## Build & Test Process

- Debug build

  ```sh
  cmake -B build/debug -DCMAKE_BUILD_TYPE=Debug
  cmake --build build/debug
  ```

- Release build

  ```sh
  cmake -B build/release -DCMAKE_BUILD_TYPE=Release
  cmake --build build/release
  ```

- Start server locally

  ```sh
  ./build/debug/tcp_server <IPaddress> <Port>
  ```
