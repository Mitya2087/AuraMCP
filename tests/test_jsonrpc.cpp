#include <gtest/gtest.h>

#include <jsonrpc/parser.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

using namespace jsonrpc;

TEST(ParserTest, ParseRequest) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "subtract", "params": [42, 23], "id": 1})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "subtract");
  EXPECT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 1);
}

TEST(ParserTest, ParseNotification) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "update", "params": [1,2,3]})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(msg));
  auto notif = std::get<JsonNotification>(msg);
  EXPECT_EQ(notif.method, "update");
}

TEST(ParserTest, ParseResponse) {
  std::string raw = R"({"jsonrpc": "2.0", "result": 19, "id": 1})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(std::holds_alternative<int64_t>(resp.id));
}

TEST(ParserTest, ParseError) {
  std::string raw =
      R"({"jsonrpc": "2.0", "error": {"code": -32601, "message": "Method not found"}, "id": "1"})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonError>(msg));
  auto err = std::get<JsonError>(msg);
  EXPECT_EQ(err.error.code, -32601);
}

TEST(ParserTest, ParseInvalid) {
  std::string raw = R"({"jsonrpc": "2.0"})";
  EXPECT_THROW(JsonRpcParser::parse(raw), std::invalid_argument);
}

TEST(JsonRpcTest, ParseRequestWithStringId) {
    std::string raw_json = R"({
        "jsonrpc": "2.0",
        "id": "uuid-1234-5678",
        "method": "tools/call",
        "params": {}
    })";

    json j = json::parse(raw_json);
    JsonRequest req = j.get<JsonRequest>();

    // Проверяем, что std::variant правильно понял, что внутри лежит строка
    ASSERT_TRUE(std::holds_alternative<std::string>(req.id));
    EXPECT_EQ(std::get<std::string>(req.id), "uuid-1234-5678");
}

TEST(JsonRpcTest, ParseRequestWithDeeplyNestedParams) {
    // Эмуляция сложного аргумента от LLM
    std::string raw_json = R"({
        "jsonrpc": "2.0",
        "id": 42,
        "method": "configure",
        "params": {
            "settings": {
                "features": ["auto-save", "dark-mode"],
                "threshold": 0.95
            }
        }
    })";

    json j = json::parse(raw_json);
    JsonRequest req = j.get<JsonRequest>();

    ASSERT_TRUE(req.params.has_value());
    
    // Проверяем, что nlohmann::json внутри нашей структуры корректно держит вложенность
    auto params_obj = req.params.value();
    ASSERT_TRUE(params_obj.contains("settings"));
    EXPECT_EQ(params_obj["settings"]["threshold"].get<double>(), 0.95);
    EXPECT_EQ(params_obj["settings"]["features"][1].get<std::string>(), "dark-mode");
}