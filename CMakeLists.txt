cmake_minimum_required(VERSION 4.1.0)
project(Orderbook)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG     v1.17.0
)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)


add_compile_options(-Wall -Wextra -Werrors)
add_executable(Orderbook book/orderbook.cpp parser/parser.cpp main.cpp)

target_include_directories(Orderbook PRIVATE book)

enable_testing()
add_executable(orderbook_tests
  tests/orderbook_tests.cpp
  book/orderbook.cpp
  parser/parser.cpp)

target_include_directories(orderbook_tests PRIVATE book)
target_link_libraries(orderbook_tests PRIVATE gtest_main)

include(GoogleTest)
gtest_discover_tests(orderbook_tests)
