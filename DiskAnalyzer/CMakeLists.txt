cmake_minimum_required(VERSION 3.15)
project(DiskManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /O2 /utf-8)
    add_definitions(-DUNICODE -D_UNICODE)
endif()

file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "src/*.h")

add_executable(DiskManager ${SOURCES} ${HEADERS})
target_link_libraries(DiskManager PRIVATE Shlwapi Ole32)