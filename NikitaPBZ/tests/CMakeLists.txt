cmake_minimum_required(VERSION 3.14)
project(Tests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT MSVC)
    add_link_options(-static)
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()


include(FetchContent)

if(MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) 
endif()

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.15.2 
)
FetchContent_MakeAvailable(googletest)


enable_testing()

add_executable(Tests ./tests.cpp    
)


add_library(sqlite3_static STATIC "../src/sqlite/sqlite3.c")

target_sources(Tests PRIVATE "../src/dboperations.cpp")

target_link_libraries(Tests PRIVATE 
    GTest::gtest 
    GTest::gtest_main
    sqlite3_static
)

add_test(NAME MyGTests COMMAND Tests)

target_include_directories(Tests PRIVATE "../src" .)

target_include_directories(sqlite3_static PRIVATE "../src/sqlite") 