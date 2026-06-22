cmake_minimum_required(VERSION 3.15)
project(DiskManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    # /W4: 严格警告 /O2: 极限优化 /utf-8: 编码 /MP: 多核并行编译
    add_compile_options(/W4 /O2 /utf-8 /MP)
    add_definitions(-DUNICODE -D_UNICODE)
endif()

file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "src/*.h")

add_executable(DiskManager ${SOURCES} ${HEADERS})
target_link_libraries(DiskManager PRIVATE Shlwapi Ole32)