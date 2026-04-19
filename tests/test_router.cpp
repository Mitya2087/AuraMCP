#include <gtest/gtest.h>
#include <mcp/router.hpp>
#include <mcp/tool_registry.hpp>
#include <future>
#include <chrono>
#include <thread>

using namespace mcp;
using json = nlohmann::json;

TEST(RouterTest, RejectsCallsBeforeInitialization) {
    ToolRegistry registry;
    std::string sent_response;
    
    Router router(registry, [&](const std::string& msg) {
        sent_response = msg;
    });

    jsonrpc::JsonRequest req;
    req.method = "tools/call";
    req.id = 1;

    router.handle_request(req);

    // Проверяем, что Роутер отбил запрос ошибкой "Server not initialized" (-32600)
    json response_json = json::parse(sent_response);
    ASSERT_TRUE(response_json.contains("error"));
    EXPECT_EQ(response_json["error"]["code"], static_cast<int>(jsonrpc::RpcErrorCode::InvalidRequest));
}

TEST(RouterTest, InitializeHandshake) {
    ToolRegistry registry;
    std::string sent_response;
    
    Router router(registry, [&](const std::string& msg) {
        sent_response = msg;
    });

    jsonrpc::JsonRequest req;
    req.method = "initialize";
    req.id = 42;

    router.handle_request(req);

    json response_json = json::parse(sent_response);
    ASSERT_TRUE(response_json.contains("result"));
    EXPECT_EQ(response_json["result"]["protocolVersion"], "2024-11-05");
}

TEST(RouterTest, AsyncToolExecution) {
    ToolRegistry registry;
    
    // Регистрируем тулзу, которая имитирует долгую работу
    registry.register_tool("slow_ping", "Pings slowly", json::object(), 
        [](const json& args, ToolContext& ctx) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            return ToolResult::make_text("pong");
        }
    );

    // Магия для ожидания ответа из асинхронного потока
    std::promise<std::string> response_promise;
    auto response_future = response_promise.get_future();

    Router router(registry, [&](const std::string& msg) {
        response_promise.set_value(msg);
    });

    // 1. Инициализируем сервер (проходим стейт-машину)
    jsonrpc::JsonRequest init_req;
    init_req.method = "initialize";
    init_req.id = 1;
    router.handle_request(init_req);

    // Сбрасываем promise для второго запроса
    response_promise = std::promise<std::string>();
    response_future = response_promise.get_future();

    router.handle_notification("notifications/initialized", json::object());

    // 2. Вызываем инструмент
    jsonrpc::JsonRequest call_req;
    call_req.method = "tools/call";
    call_req.id = 2;
    call_req.params = {{"name", "slow_ping"}, {"arguments", json::object()}};
    
    router.handle_request(call_req);

    // Ждем результата из фонового потока (максимум 1 секунду)
    ASSERT_EQ(response_future.wait_for(std::chrono::seconds(1)), std::future_status::ready);
    
    std::string final_response = response_future.get();
    json response_json = json::parse(final_response);

    ASSERT_TRUE(response_json.contains("result"));
    EXPECT_EQ(response_json["result"]["content"][0]["text"], "pong");
}