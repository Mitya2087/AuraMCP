#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Создаем тестовый набор "ParserTest", тест называется "EmptyJsonParse"
TEST(ParserTest, EmptyJsonParse) {
    // Имитируем сырую строку, которая могла бы прийти от транспорта
    std::string raw_json = "{}";
    
    // Пытаемся распарсить
    json parsed = json::parse(raw_json);
    
    // Проверяем, что парсер понял, что это объект, и что он пустой
    EXPECT_TRUE(parsed.is_object());
    EXPECT_TRUE(parsed.empty());
}