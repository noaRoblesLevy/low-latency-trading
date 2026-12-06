cmake_minimum_required(VERSION 3.16)
project(low_latency_trading CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # voor clangd / LSP in Vim

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# -O3 en -march=native zoals in hoofdstuk 3: laat de compiler alles uit de CPU halen.
add_compile_options(-Wall -Wextra -Wpedantic -Werror)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native")

find_package(Threads REQUIRED)

# Header-only bouwstenen uit hoofdstuk 4.
add_library(common INTERFACE)
target_include_directories(common INTERFACE ${CMAKE_SOURCE_DIR}/common)
target_link_libraries(common INTERFACE Threads::Threads)

enable_testing()
foreach(t test_mem_pool test_lf_queue)
  add_executable(${t} tests/${t}.cpp)
  target_link_libraries(${t} PRIVATE common)
  add_test(NAME ${t} COMMAND ${t})
endforeach()

add_executable(thread_example examples/thread_example.cpp)
target_link_libraries(thread_example PRIVATE common)
