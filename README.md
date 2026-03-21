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

- Start client

  By default it is manual mode. With `--auto`, the client periodically (5ms) sends message count to
  server.

  ```sh
  ./build/debug/tcp_server <IPaddress> <Port> [--auto]
  ```
