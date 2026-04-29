#include "mcp/server.hpp"
#include "mcp/stdio_transport.hpp"
#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

int main() {
    // 1. Создаем транспорт
    auto transport = std::make_shared<mcp::StdioTransport>(std::cin, std::cout);
    
    // 2. Инициализируем сервер
    mcp::Server server("AuraWeather", "1.0.0", transport);

    // 3. Регистрируем инструменты напрямую через понятный интерфейс
    server.register_tool(
        "get_weather", 
        "Returns the current weather for a given city.", 
        R"({
            "type": "object",
            "properties": {
                "city": { "type": "string" }
            },
            "required": ["city"]
        })"_json,
        [](const json& args, mcp::ToolContext& ctx) {
            std::string city = args.value("city", "Unknown");
            std::string result = "Погода в городе " + city + ": Ясно, +22 градуса.";
            return mcp::ToolResult::make_text(result);
        }
    );

    // Можно так же легко добавить ресурсы или промпты
    // server.register_prompt("test", "test desc", "test text");

    // 4. Жмем память и запускаем
    server.run();

    return 0;
}