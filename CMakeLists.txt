cmake_minimum_required(VERSION 3.21)

project(codecrafters-dns-server)

set(CMAKE_C_STANDARD 23) # Enable the C23 standard
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_FLAGS
    "-Wall -Wextra -Werror -Wpointer-arith -Wundef -Wcast-qual -Wwrite-strings -Wshadow -Wfloat-equal -Wpedantic"
)

# ------------------------------ GTEST ------------------------------

if(LOCAL)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP
        1)

  # For Windows: Prevent overriding the parent project's compiler/linker
  # settings
  set(gtest_force_shared_crt
      ON
      CACHE BOOL "" FORCE)
  set(FETCHCONTENT_QUIET OFF)
  FetchContent_MakeAvailable(googletest)

endif()

# ------------------------------ BUILD ------------------------------

add_library(dns-server-lib STATIC src/message.c src/processing.c src/server.c
                                  src/utils.c src/utils.c src/vector.c)

target_include_directories(dns-server-lib PUBLIC src)

add_executable(dns-server src/main.c)
target_link_libraries(dns-server PRIVATE dns-server-lib)

# ------------------------------ TESTS ------------------------------

if(LOCAL)
  enable_testing()
  include(GoogleTest)

  add_executable(dns-server-test test/message.cpp)
  target_link_libraries(dns-server-test dns-server-lib GTest::gmock_main)

  gtest_discover_tests(dns-server-test)
endif()
