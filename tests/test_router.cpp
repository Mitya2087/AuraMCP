#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include "mcp/server.hpp"
#include "mcp/transport.hpp"
#include <memory>
#include <string>

using json = nlohmann::json;

// Исправленный мок-транспорт, точно соответствующий ITransport
class MockTransport : public mcp::ITransport {
public:
    std::function<void(const std::string&)> message_handler;
    std::string last_response;

    void start() override {}
    void stop() override {}
    
    void set_message_handler(std::function<void(const std::string&)> handler) override {
        message_handler = std::move(handler);
    }
    
    // Внимание: метод должен называться send, как в твоем ITransport!
    void send(const std::string& message) override {
        last_response = message;
    }
};

class RouterTest : public ::testing::Test {
protected:
    std::shared_ptr<MockTransport> transport;
    std::unique_ptr<mcp::Server> server;

    void SetUp() override {
        transport = std::make_shared<MockTransport>();
        server = std::make_unique<mcp::Server>("TestServer", "1.0.0", transport);
    }

    // Хелпер для быстрой отправки JSON и получения ответа в виде JSON
    json send_and_receive(const json& request) {
        transport->last_response.clear(); 
        
        transport->message_handler(request.dump());
        
        if (transport->last_response.empty()) {
            return json::object(); 
        }
        return json::parse(transport->last_response);
    }
};

// 1. Тест рукопожатия (Handshake) - обязателен для любого клиента
TEST_F(RouterTest, InitializeHandshake) {
    json req = {
        {"jsonrpc", "2.0"},
        {"id", 1},
        {"method", "initialize"},
        {"params", {
            {"protocolVersion", "2024-11-05"},
            {"capabilities", json::object()},
            {"clientInfo", {{"name", "AuraHub_Client"}, {"version", "1.0"}}}
        }}
    };

    json res = send_and_receive(req);
    
    EXPECT_EQ(res["id"], 1);
    EXPECT_EQ(res["result"]["serverInfo"]["name"], "AuraMCP_Core");
    // Проверяем, что сервер объявляет поддержку всех трех фичей
    EXPECT_TRUE(res["result"]["capabilities"].contains("tools"));
    EXPECT_TRUE(res["result"]["capabilities"].contains("resources"));
    EXPECT_TRUE(res["result"]["capabilities"].contains("prompts"));
}

// 2. Тест успешного вызова инструмента
TEST_F(RouterTest, ToolExecutionSuccess) {
    server->register_tool("calc_sum", "Adds two numbers", 
        R"({"type":"object", "properties":{"a":{"type":"number"}, "b":{"type":"number"}}})"_json,
        [](const json& args, mcp::ToolContext&) {
            int sum = args["a"].get<int>() + args["b"].get<int>();
            return mcp::ToolResult::make_text(std::to_string(sum));
        }
    );
    server->optimize_memory();

    json req = {
        {"jsonrpc", "2.0"},
        {"id", 2},
        {"method", "tools/call"},
        {"params", {{"name", "calc_sum"}, {"arguments", {{"a", 5}, {"b", 7}}}}}
    };

    json res = send_and_receive(req);
    
    EXPECT_EQ(res["id"], 2);
    EXPECT_FALSE(res["result"]["isError"]);
    EXPECT_EQ(res["result"]["content"][0]["text"], "12");
}

// 4. Тест списка и чтения ресурсов
TEST_F(RouterTest, ResourcesListAndRead) {
    server->register_resource("db://users", "User DB", "application/json", "{\"users\":[]}");
    server->optimize_memory();

    json list_req = {
        {"jsonrpc", "2.0"},
        {"id", 4},
        {"method", "resources/list"}
    };
    json list_res = send_and_receive(list_req);
    EXPECT_EQ(list_res["result"][0]["uri"], "db://users");

    json read_req = {
        {"jsonrpc", "2.0"},
        {"id", 5},
        {"method", "resources/read"},
        {"params", {{"uri", "db://users"}}}
    };
    json read_res = send_and_receive(read_req);
    EXPECT_EQ(read_res["result"]["contents"][0]["text"], "{\"users\":[]}");
}

// 5. Тест получения промптов
TEST_F(RouterTest, PromptsListAndGet) {
    server->register_prompt("debug", "Debug prompt", "Fix the following code:");
    server->optimize_memory();

    json get_req = {
        {"jsonrpc", "2.0"},
        {"id", 6},
        {"method", "prompts/get"},
        {"params", {{"name", "debug"}}}
    };
    json get_res = send_and_receive(get_req);
    EXPECT_EQ(get_res["result"]["description"], "debug");
    EXPECT_EQ(get_res["result"]["messages"][0]["content"][0]["text"], "Fix the following code:");
}

// 6. Тест неизвестного метода и нотификаций (сервер должен промолчать)
TEST_F(RouterTest, UnknownMethodIsIgnored) {
    json req = {
        {"jsonrpc", "2.0"},
        {"method", "notifications/initialized"} // Метод без id (нотификация)
    };

    transport->last_response = "DIRTY_STATE";
    json res = send_and_receive(req);
    
    // Роутер должен вернуть "", поэтому хелпер вернет пустой json::object
    EXPECT_TRUE(res.empty());
}

// 7. Тест Пинга
TEST_F(RouterTest, ToolExecutionNotFound) {
    server->optimize_memory(); 

    json req = {
        {"jsonrpc", "2.0"},
        {"id", 3},
        {"method", "tools/call"},
        {"params", {{"name", "ghost_tool"}, {"arguments", json::object()}}}
    };

    json res = send_and_receive(req);
    
    EXPECT_EQ(res["id"], 3);
    EXPECT_TRUE(res["result"]["isError"]);
    
    std::string err_msg = res["result"]["content"][0]["text"];
    EXPECT_TRUE(err_msg.find("Tool not found") != std::string::npos);
}