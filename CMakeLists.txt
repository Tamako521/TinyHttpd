cmake_minimum_required(VERSION 3.16)

project(TinyHttpd LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(TinyHttpd
    main.cpp
    src/core/server.cpp
    src/core/thread_pool.cpp
    src/http/http_parser.cpp
    src/http/http_response.cpp
    src/net/winsock_runtime.cpp
    src/static/static_file_handler.cpp
    src/utils/config.cpp
    src/utils/logger.cpp
)

target_include_directories(TinyHttpd PRIVATE include)

if (MSVC)
    target_compile_options(TinyHttpd PRIVATE /W4 /utf-8)
else()
    target_compile_options(TinyHttpd PRIVATE -Wall -Wextra -pedantic)
endif()

if (WIN32)
    target_link_libraries(TinyHttpd PRIVATE ws2_32)
endif()

add_custom_command(TARGET TinyHttpd POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/public
            $<TARGET_FILE_DIR:TinyHttpd>/public
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/config
            $<TARGET_FILE_DIR:TinyHttpd>/config
    COMMENT "Copying runtime public and config directories"
)
