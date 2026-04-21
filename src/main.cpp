#include <mcp/server.hpp>
#include <iostream>

using json = nlohmann::json;

int main() {
    mcp::Server server("AuraWeather", "1.0.0");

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
            std::string city = args.value("city", "Unknown");
            
            std::string result = "Погода в городе " + city + ": Ясно, +22 градуса.";
            
            return mcp::ToolResult::make_text(result);
        }
    );

    server.run_stdio();

    return 0;
}