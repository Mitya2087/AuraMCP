#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include "mcp/server.hpp"
#include "mcp/transport.hpp"
#include <memory>
#include <string>
#include <vector>

using json = nlohmann::json;

class SyncMockTransport : public mcp::ITransport {
public:
    std::function<void(const std::string&)> handler;
    std::string last_out;
    void start() override {}
    void stop() override {}
    void set_message_handler(std::function<void(const std::string&)> h) override { handler = h; }
    void send(const std::string& m) override { last_out = m; }
};

class StressTest : public ::testing::Test {
protected:
    std::shared_ptr<SyncMockTransport> transport;
    std::unique_ptr<mcp::Server> server;

    void SetUp() override {
        transport = std::make_shared<SyncMockTransport>();
        server = std::make_unique<mcp::Server>("AuraStress", "2.0", transport);
    }

    json send(const json& j) {
        transport->last_out.clear();
        transport->handler(j.dump());
        return transport->last_out.empty() ? json::object() : json::parse(transport->last_out);
    }
};

TEST_F(StressTest, TenThousandToolsOptimization) {
    for (int i = 0; i < 10000; ++i) {
        server->register_tool("tool_" + std::to_string(i), "desc", json::object(),
            [i](const json&, mcp::ToolContext&) { 
                return mcp::ToolResult::make_text(std::to_string(i)); 
            });
    }
    
    server->run(); 

    json req = {{"jsonrpc", "2.0"}, {"id", 1}, {"method", "tools/call"}, 
                {"params", {{"name", "tool_9999"}, {"arguments", json::object()}}}};
    json res = send(req);
    EXPECT_EQ(res["result"]["content"][0]["text"], "9999");
}

TEST_F(StressTest, HeavyResourceHandling) {
    std::string large_uri = "mcp://aura/storage/" + std::string(5000, 'x');
    std::string huge_blob(1024 * 1024 * 5, 'B'); 

    // В нашей реализации это просто строка, а не лямбда
    server->register_resource(large_uri, "HugeBlob", "application/octet-stream", huge_blob);
    
    server->run();

    json req = {{"jsonrpc", "2.0"}, {"id", "unique_id"}, {"method", "resources/read"}, 
                {"params", {{"uri", large_uri}}}};
    json res = send(req);
    
    EXPECT_EQ(res["result"]["contents"][0]["text"].get<std::string>().size(), huge_blob.size());
}

TEST_F(StressTest, MalformedJsonDoesNotCrash) {
    server->run();
    // Просто проверяем, что вызов не уронит сервер
    EXPECT_NO_THROW({
        transport->handler("{{{ not a json");
    });
}

TEST_F(StressTest, EmptyPromptArgs) {
    // В register_prompt передаем только строки
    server->register_prompt("style_transfer", "desc", "Styled text");
    server->run();

    json req = {{"jsonrpc", "2.0"}, {"id", 7}, {"method", "prompts/get"}, 
                {"params", {{"name", "style_transfer"}}}};
    
    json res = send(req);
    EXPECT_EQ(res["result"]["messages"][0]["content"][0]["text"], "Styled text");
}

TEST_F(StressTest, ToolHotSwap) {
    server->register_tool("calc", "v1", json::object(),
        [](const json&, mcp::ToolContext&) { return mcp::ToolResult::make_text("v1"); });
    server->run();

    server->register_tool("calc", "v2", json::object(),
        [](const json&, mcp::ToolContext&) { return mcp::ToolResult::make_text("v2"); });

    json req = {{"jsonrpc", "2.0"}, {"id", 8}, {"method", "tools/call"}, 
                {"params", {{"name", "calc"}, {"arguments", json::object()}}}};
    json res = send(req);
    EXPECT_EQ(res["result"]["content"][0]["text"], "v2");
}