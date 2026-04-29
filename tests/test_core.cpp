#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include "mcp/server.hpp"
#include "mcp/transport.hpp"

class MockTransport : public mcp::ITransport {
public:
    std::function<void(const std::string&)> msg_handler;
    std::string last_response;

    void start() override {}
    void stop() override {}
    
    void set_message_handler(std::function<void(const std::string&)> handler) override {
        msg_handler = std::move(handler);
    }
    
    // Внимание: метод должен называться send, как в твоем ITransport!
    void send(const std::string& message) override {
        last_response = message;
    }
};

TEST(AuraMCPTest, ResourcesListAndRead) {
    auto transport = std::make_shared<MockTransport>();
    mcp::Server server("AuraMCP", "1.0", transport);

    server.get_resources().register_resource("file:///logs.txt", "System Logs", "text/plain", "Error: Null pointer");
    server.optimize_memory();

    nlohmann::json list_req = {
        {"jsonrpc", "2.0"}, 
        {"id", 1}, 
        {"method", "resources/list"}
    };
    transport->msg_handler(list_req.dump());

    auto list_res = nlohmann::json::parse(transport->last_response);
    EXPECT_EQ(list_res["result"][0]["uri"], "file:///logs.txt");
    EXPECT_EQ(list_res["result"][0]["name"], "System Logs");

    nlohmann::json read_req = {
        {"jsonrpc", "2.0"}, 
        {"id", 2}, 
        {"method", "resources/read"}, 
        {"params", {{"uri", "file:///logs.txt"}}}
    };
    transport->msg_handler(read_req.dump());

    auto read_res = nlohmann::json::parse(transport->last_response);
    EXPECT_EQ(read_res["result"]["contents"][0]["text"], "Error: Null pointer");
}

TEST(AuraMCPTest, PromptsListAndGet) {
    auto transport = std::make_shared<MockTransport>();
    mcp::Server server("AuraMCP", "1.0", transport);

    server.get_prompts().register_prompt("review", "Code Review", "Review this code for memory leaks.");
    server.optimize_memory();

    nlohmann::json list_req = {
        {"jsonrpc", "2.0"}, 
        {"id", 1}, 
        {"method", "prompts/list"}
    };
    transport->msg_handler(list_req.dump());

    auto list_res = nlohmann::json::parse(transport->last_response);
    EXPECT_EQ(list_res["result"][0]["name"], "review");

    nlohmann::json get_req = {
        {"jsonrpc", "2.0"}, 
        {"id", 2}, 
        {"method", "prompts/get"}, 
        {"params", {{"name", "review"}}}
    };
    transport->msg_handler(get_req.dump());

    auto get_res = nlohmann::json::parse(transport->last_response);
    EXPECT_EQ(get_res["result"]["description"], "review");
    EXPECT_EQ(get_res["result"]["messages"][0]["content"][0]["text"], "Review this code for memory leaks.");
}