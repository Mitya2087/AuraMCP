#include <gtest/gtest.h>
#include <mcp/tool_registry.hpp>

using namespace mcp;
using json = nlohmann::json;

TEST(ToolRegistryTest, RegisterAndExecuteTool) {
    ToolRegistry registry;

    // Регистрируем тестовый инструмент
    registry.register_tool(
        "sum", 
        "Adds two numbers", 
        json::object(), 
        [](const json& args, ToolContext& ctx) {
            int a = args.value("a", 0);
            int b = args.value("b", 0);
            return ToolResult::make_text(std::to_string(a + b));
        }
    );

    // Проверяем метаданные
    auto metadata = registry.get_all_metadata();
    ASSERT_EQ(metadata.size(), 1);
    EXPECT_EQ(metadata[0]["name"], "sum");

    // Выполняем инструмент
    json args = {{"a", 5}, {"b", 7}};
    ToolResult result = registry.execute("sum", args);

    EXPECT_FALSE(result.is_error);
    ASSERT_EQ(result.content.size(), 1);
    EXPECT_EQ(result.content[0]["text"], "12");
}

TEST(ToolRegistryTest, ExecuteUnknownToolReturnsError) {
    mcp::ToolRegistry registry;
    // Реестр пуст
    
    nlohmann::json args = nlohmann::json::object();
    mcp::ToolResult result = registry.execute("unknown_command", args);
    
    // Теперь мы проверяем флаг, а не ловим исключение
    EXPECT_TRUE(result.is_error);
    EXPECT_FALSE(result.content.empty());
    
    // Проверяем, что в тексте ошибки есть нужное сообщение
    std::string error_text = result.content[0]["text"];
    EXPECT_TRUE(error_text.find("Tool not found") != std::string::npos);
}