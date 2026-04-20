#include <mcp/server.hpp>
#include <iostream>

using json = nlohmann::json;

int main() {
    // 1. Инициализация сервера
    mcp::Server server("AuraWeather", "1.0.0");

    // 2. Регистрация инструмента
    server.add_tool(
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
            // Вытаскиваем аргументы
            std::string city = args.value("city", "Unknown");
            
            // Бизнес-логика (здесь мог бы быть HTTP-запрос)
            std::string result = "Погода в городе " + city + ": Ясно, +22 градуса.";
            
            // Возвращаем стандартизированный ответ
            return mcp::ToolResult::make_text(result);
        }
    );

    // 3. Запуск сервера (блокирующий вызов)
    server.run_stdio();

    return 0;
}