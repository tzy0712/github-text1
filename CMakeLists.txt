cmake_minimum_required(VERSION 3.16)

project(music_manager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# 业务模块静态库：四个并行开发的模块都会进入这里。
add_library(music_core STATIC
    src/song_store.cpp
    src/min_heap.cpp
    src/music_service.cpp
    src/display.cpp
)
target_include_directories(music_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(WIN32)
    # Windows 下 ShellExecuteA 需要 shell32。
    target_link_libraries(music_core PUBLIC shell32)
endif()

# 主程序：CLI 实现 + 主入口。
add_executable(music_manager
    src/main.cpp
    src/cli.cpp
)
target_link_libraries(music_manager PRIVATE music_core)

# 童中延负责的 CLI 独立测试。
add_executable(test_cli
    tests/test_cli.cpp
    src/cli.cpp
)
target_link_libraries(test_cli PRIVATE music_core)

enable_testing()
add_test(NAME test_cli COMMAND test_cli)
