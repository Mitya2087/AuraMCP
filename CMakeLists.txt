cmake_minimum_required(VERSION 3.14)

project(McpCppLib VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

add_library(mcp_server
    src/parser.cpp
    src/stdio_transport.cpp
    src/router.cpp
    src/server.cpp
    include/jsonrpc/jsonId.h
    include/jsonrpc/jsonRequest.h
    include/jsonrpc/jsonResponse.h
    include/jsonrpc/jsonNotification.h
    include/jsonrpc/jsonException.h
    include/jsonrpc/parser.h
)

target_include_directories(mcp_server 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(mcp_server PRIVATE nlohmann_json::nlohmann_json)

add_executable(aura_mcp_server
    src/main.cpp
)
target_link_libraries(aura_mcp_server PRIVATE mcp_server nlohmann_json::nlohmann_json)

if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    enable_testing()

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(mcp_tests
        tests/test_queue.cpp
        tests/test_transport.cpp
        tests/test_jsonrpc.cpp
        tests/test_registry.cpp
        tests/test_router.cpp
        tests/test_server.cpp
        tests/test_core.cpp
        tests/test_stress_scenarios.cpp
    )

    target_link_libraries(mcp_tests
        PRIVATE 
        mcp_server
        GTest::gtest_main
        nlohmann_json::nlohmann_json
    )


    include(GoogleTest)
    gtest_discover_tests(mcp_tests)
endif()