cmake_minimum_required(VERSION 3.14)

# Название вашего проекта (библиотеки)
project(McpCppLib VERSION 0.1.0 LANGUAGES CXX)

# Задаем стандарт C++ (17 вполне достаточно, можно 20)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF) # Отключаем специфичные для компиляторов расширения

# ==========================================
# 1. ЗАВИСИМОСТИ БИБЛИОТЕКИ (nlohmann/json)
# ==========================================
include(FetchContent)

FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3 # Стабильная версия
)
FetchContent_MakeAvailable(json)

# ==========================================
# 2. СБОРКА САМОЙ БИБЛИОТЕКИ
# ==========================================
# Указываем исходники нашей библиотеки
add_library(mcp_server
    src/parser.cpp
    src/jsonrpc/jsonRequest.h
    src/jsonrpc/jsonResponse.h
    src/jsonrpc/jsonNotification.h
    src/jsonrpc/jsonError.h
    # сюда потом добавите src/router.cpp, src/stdio_transport.cpp и т.д.
)

# Указываем папки с заголовочными файлами
target_include_directories(mcp_server 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Линкуем JSON к нашей библиотеке.
# PRIVATE означает, что JSON нужен нам внутри для реализации (в .cpp файлах), 
# и мы не заставляем внешний Qt-проект тоже компилироваться с этим JSON-ом.
target_link_libraries(mcp_server PRIVATE nlohmann_json::nlohmann_json)


# ==========================================
# 3. ТЕСТЫ (GTest)
# ==========================================
# Оборачиваем тесты в условие, чтобы Qt-проект не компилировал ваши тесты 
# когда подключит библиотеку через add_subdirectory()
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    enable_testing()

    # Автоматически скачиваем свежий Google Test
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    # Для Windows отключаем лишнее, чтобы не было конфликтов рантайма
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    # Создаем исполняемый файл для тестов
    add_executable(mcp_tests
        tests/tests.cpp # Ваш файл с тестами из папки tests
    )

    # Линкуем к тестам нашу библиотеку и сам GTest
    target_link_libraries(mcp_tests
        PRIVATE 
        mcp_server      # Тестируем нашу либу
        GTest::gtest_main # Подтягивает GTest и дефолтную функцию main() для тестов
        nlohmann_json::nlohmann_json # Подтягивает заголовки json для тестов
    )

    target_include_directories(mcp_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

    # Регистрируем тесты в CTest, чтобы можно было запускать их командой ctest
    include(GoogleTest)
    gtest_discover_tests(mcp_tests)
endif()