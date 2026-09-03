# C++ Model Context Protocol (MCP) Server Framework

Легковесная реализация сервера по спецификации **Model Context Protocol (MCP)** (версия протокола `2024-11-05`) на базе стандарта **C++17/20**. 

Проект предоставляет модульную архитектуру для интеграции LLM-агентов (Claude Desktop, Cursor и др.) с внешними инструментами, контекстными ресурсами и шаблонами промптов через стандартный протокол взаимодействия.

---

## Архитектура и ключевые особенности

1. **Собственный движок JSON-RPC 2.0:**
   * Полная поддержка спецификации: запросы (`Request`), уведомления (`Notification`), ответы (`Response`) и пакетная обработка (`Batching`).
   * Типобезопасная работа с идентификаторами сообщений (`RpcId` на базе `std::variant<std::monostate, int64_t, std::string>`).
   * Строгая валидация и обработка ошибок со стандартными кодами (`-32700 Parse error`, `-32600 Invalid request`, `-32601 Method not found` и т.д.).

2. **Абстракция транспортного уровня (`ITransport`):**
   * Логика протокола отделена от канала передачи данных.
   * Из коробки реализован `StdioTransport` (потокобезопасная работа с `stdin`/`stdout`, строчный фрейминг сообщений).
   * Возможность расширения другими транспортами (TCP, WebSockets, HTTP SSE) без изменения ядра сервера.

3. **Поддержка примитивов MCP:**
   * **Tools (`ToolRegistry`):** регистрация исполняемых функций с JSON Schema валидацией аргументов и контекстом вызова (`ToolContext`).
   * **Resources (`ResourceRegistry`):** отдача текстовых данных и контекста по URI.
   * **Prompts (`PromptRegistry`):** управление предопределенными шаблонами промптов.

4. **Оптимизация ресурсов:**
   * Использование `std::string_view`, перемещающей семантики (`std::move`) и минимизация лишних копирований при парсинге.
   * Этап оптимизации памяти после инициализации реестров (`shrink_to_fit`).

---

## Структура проекта

```text
.
├── include/
│   ├── jsonrpc/
│   │   ├── jsonException.h      # Коды ошибок и исключения JSON-RPC
│   │   ├── jsonId.h             # Полиморфный идентификатор (int/string/null)
│   │   ├── jsonNotification.h   # Структура и сериализация нотификаций
│   │   ├── jsonRequest.h        # Структура и сериализация запросов
│   │   ├── jsonResponse.h       # Структуры ответов и ошибок
│   │   └── parser.h             # Интерфейс парсера сообщений
│   └── mcp/
│       ├── prompt_registry.hpp  # Реестр промптов
│       ├── resource_registry.hpp# Реестр ресурсов
│       ├── tool_registry.hpp    # Реестр инструментов и вызов хэндлеров
│       ├── router.hpp           # Диспетчеризация MCP-методов
│       ├── server.hpp           # Основной класс сервера и жизненный цикл
│       ├── stdio_transport.hpp  # Реализация транспорта через stdio
│       ├── transport.hpp        # Интерфейс транспорта
│       └── types.hpp            # Базовые структуры данных MCP
├── src/
│   ├── parser.cpp               # Парсинг и валидация входящего JSON
│   ├── router.cpp               # Обработка методов MCP (initialize, tools/* и т.д.)
│   ├── server.cpp               # Инициализация и оркестрация компонентов
│   └── stdio_transport.cpp      # Чтение/запись потоков ввода-вывода
└── main.cpp                     # Пример интеграции и запуска сервера
```

---

## Поддерживаемые методы MCP

| Метод | Описание |
|---|---|
| `initialize` | Хэндшейк, согласование версии протокола (`2024-11-05`) и передача capabilities |
| `ping` | Проверка доступности сервера |
| `tools/list` | Получение списка доступных инструментов и их JSON Schema |
| `tools/call` | Вызов зарегистрированного инструмента с аргументами |
| `resources/list` | Получение списка доступных контекстных ресурсов |
| `resources/read` | Чтение содержимого ресурса по `uri` |
| `prompts/list` | Список доступных шаблонов промптов |
| `prompts/get` | Получение шаблона промпта по имени |

---

## Пример использования

```cpp
#include "mcp/server.hpp"
#include "mcp/stdio_transport.hpp"
#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

int main() {
    // 1. Инициализируем транспорт (stdin / stdout)
    auto transport = std::make_shared<mcp::StdioTransport>(std::cin, std::cout);

    // 2. Создаем экземпляр сервера
    mcp::Server server("WeatherService", "1.0.0", transport);

    // 3. Регистрируем инструмент
    server.register_tool(
        "get_weather", 
        "Возвращает текущую погоду для указанного города", 
        R"({
            "type": "object",
            "properties": {
                "city": { "type": "string" }
            },
            "required": ["city"]
        })"_json,
        [](const json& args, mcp::ToolContext& ctx) {
            std::string city = args.value("city", "Unknown");
            return mcp::ToolResult::make_text("Погода в " + city + ": Ясно, +20°C");
        }
    );

    // 4. Регистрируем ресурс
    server.register_resource(
        "config://app_settings", 
        "App Config", 
        "text/plain", 
        "debug_mode=true"
    );

    // 5. Запуск цикла обработки входящих сообщений
    server.run();

    return 0;
}
```

---

## Требования и зависимости

* **Компилятор C++:** поддержка стандарта C++17 (рекомендуется C++20) — GCC 9+, Clang 10+, MSVC 2019+.
* **Система сборки:** CMake 3.16+
* **Зависимости:**
  * [`nlohmann/json`](https://github.com/nlohmann/json) (v3.11+)

---

## Сборка и запуск

### 1. Сборка проекта

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

### 2. Интеграция с Claude Desktop

Для подключения к Claude Desktop добавьте сервер в конфигурационный файл `claude_desktop_config.json`:

```json
{
  "mcpServers": {
    "weather-server": {
      "command": "/абсолютный/путь/к/бинарнику/mcp_server"
    }
  }
}
```

---
