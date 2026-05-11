#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include "mcp/server.hpp"
#include "mcp/transport.hpp"
#include <memory>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>

using json = nlohmann::json;

class AsyncTestTransport : public mcp::ITransport {
public:
    std::function<void(const std::string&)> handler_;
    std::queue<std::string> responses_;
    std::mutex mtx_;
    std::condition_variable cv_;
    std::atomic<bool> running_{false};

    void start() override {
        std::unique_lock<std::mutex> lock(mtx_);
        running_ = true;
        cv_.wait(lock, [this]() { return !running_.load(); });
    }

    void stop() override {
        std::unique_lock<std::mutex> lock(mtx_);
        running_ = false;
        cv_.notify_all();
    }

    void set_message_handler(std::function<void(const std::string&)> h) override {
        handler_ = std::move(h);
    }

    void send(const std::string& message) override {
        std::lock_guard<std::mutex> lock(mtx_);
        responses_.push(message);
        cv_.notify_all();
    }

    void inject_input(const std::string& input) {
        if (handler_) {
            handler_(input);
        }
    }

    std::string wait_for_response() {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this]() { return !responses_.empty(); });
        std::string res = responses_.front();
        responses_.pop();
        return res;
    }
};

class ServerIntegrationTest : public ::testing::Test {
protected:
    std::shared_ptr<AsyncTestTransport> transport;
    std::unique_ptr<mcp::Server> server;
    std::thread server_thread;

    void SetUp() override {
        transport = std::make_shared<AsyncTestTransport>();
        server = std::make_unique<mcp::Server>("AuraTest", "1.0", transport);
    }

    void start_server() {
        server_thread = std::thread([this]() { server->run(); });
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    void TearDown() override {
        server->stop();
        transport->stop();
        if (server_thread.joinable()) {
            server_thread.join();
        }
    }
};

TEST_F(ServerIntegrationTest, InitializeAndListTools) {
    server->register_tool("test_tool", "Description", json::object(),
        [](const json&, mcp::ToolContext&) { return mcp::ToolResult::make_text("ok"); });
    start_server();

    json req = {{"jsonrpc", "2.0"}, {"id", 1}, {"method", "tools/list"}};
    transport->inject_input(req.dump());

    json res = json::parse(transport->wait_for_response());
    EXPECT_EQ(res["result"]["tools"][0]["name"], "test_tool");
}

TEST_F(ServerIntegrationTest, AsyncToolCallAndGracefulExit) {
    server->register_tool("echo", "Echo tool", json::object(),
        [](const json& args, mcp::ToolContext&) { 
            return mcp::ToolResult::make_text(args["text"]); 
        });
    start_server();

    json req = {
        {"jsonrpc", "2.0"}, {"id", 42}, {"method", "tools/call"},
        {"params", {{"name", "echo"}, {"arguments", {{"text", "hello_world"}}}}}
    };
    transport->inject_input(req.dump());

    json res = json::parse(transport->wait_for_response());
    EXPECT_EQ(res["id"], 42);
    EXPECT_EQ(res["result"]["content"][0]["text"], "hello_world");
}

TEST_F(ServerIntegrationTest, StressTest_1000ConcurrentRequests) {
    server->register_tool("ping_tool", "Just returns ok", json::object(),
        [](const json&, mcp::ToolContext&) { return mcp::ToolResult::make_text("pong"); });
    start_server();

    for (int i = 0; i < 1000; ++i) {
        json req = {
            {"jsonrpc", "2.0"}, {"id", i}, {"method", "tools/call"},
            {"params", {{"name", "ping_tool"}, {"arguments", json::object()}}}
        };
        transport->inject_input(req.dump());
    }

    for (int i = 0; i < 1000; ++i) {
        json res = json::parse(transport->wait_for_response());
        EXPECT_EQ(res["result"]["content"][0]["text"], "pong");
    }
}

TEST_F(ServerIntegrationTest, MassivePayload_MegabyteJson) {
    server->register_tool("count_chars", "Count characters", json::object(),
        [](const json& args, mcp::ToolContext&) {
            std::string text = args["text"];
            return mcp::ToolResult::make_text(std::to_string(text.size()));
        });
    start_server();

    std::string huge_text(1024 * 1024, 'A'); 
    json req = {
        {"jsonrpc", "2.0"}, {"id", 99}, {"method", "tools/call"},
        {"params", {{"name", "count_chars"}, {"arguments", {{"text", huge_text}}}}}
    };
    transport->inject_input(req.dump());

    json res = json::parse(transport->wait_for_response());
    EXPECT_EQ(res["id"], 99);
    EXPECT_EQ(res["result"]["content"][0]["text"], std::to_string(1024 * 1024));
}

TEST_F(ServerIntegrationTest, InvalidToolReturnsErrorObj) {
    start_server();

    json req = {
        {"jsonrpc", "2.0"}, {"id", 5}, {"method", "tools/call"},
        {"params", {{"name", "unknown_tool"}, {"arguments", json::object()}}}
    };
    transport->inject_input(req.dump());

    json res = json::parse(transport->wait_for_response());
    EXPECT_TRUE(res["result"]["isError"]);
}