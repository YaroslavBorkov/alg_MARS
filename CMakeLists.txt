cmake_minimum_required(VERSION 3.16)
project(MarsCipher LANGUAGES CXX)

add_executable(mars main.cpp mars.cpp tests.cpp)
set_target_properties(mars PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(mars PRIVATE /W4 /utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mars PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME mars_tests COMMAND mars --test)
