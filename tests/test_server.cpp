#include <gtest/gtest.h>
#include <mcp/server.hpp>
#include <nlohmann/json.hpp>
#include <sstream>
#include <thread>
#include <chrono>

using json = nlohmann::json;

class ServerIntegrationTest : public ::testing::Test {
protected:
    std::stringstream mock_in;
    std::stringstream mock_out;
    std::streambuf* old_cin;
    std::streambuf* old_cout;

    void SetUp() override {
        old_cin = std::cin.rdbuf(mock_in.rdbuf());
        old_cout = std::cout.rdbuf(mock_out.rdbuf());
    }

    void TearDown() override {
        std::cin.rdbuf(old_cin);
        std::cout.rdbuf(old_cout);
    }
};

TEST_F(ServerIntegrationTest, InitializeAndListTools) {
    mcp::Server server("AuraTest", "1.0");

    server.add_tool("test_tool", "Description", json::object(), 
        [](const json&, mcp::ToolContext&) { return mcp::ToolResult::make_text("ok"); }
    );

    mock_in << R"({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}})" << "\n";

    // ЗАПУСК В ФОНЕ: чтобы тесты не зависли навсегда
    std::thread server_thread([&server]() { server.run_stdio(); });

    // Даем серверу время переварить mock_in
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    server.stop();
    if (server_thread.joinable()) server_thread.join();

    std::string line;
    std::vector<json> responses;
    while (std::getline(mock_out, line)) {
        if (!line.empty()) responses.push_back(json::parse(line));
    }

    ASSERT_EQ(responses.size(), 2);
    EXPECT_EQ(responses[0]["id"], 1);
    EXPECT_EQ(responses[1]["id"], 2);
    ASSERT_TRUE(responses[1]["result"].contains("tools"));
}

TEST_F(ServerIntegrationTest, HandlesGarbageInputWithoutCrashing) {
    mcp::Server server("AuraTest", "1.0");

    mock_in << "THIS IS NOT A JSON MESSAGE!!!\n";
    mock_in << "just some random text\n";
    mock_in << R"({"jsonrpc": "2.0", "id": 99, "method": "ping"})" << "\n";

    std::thread server_thread([&server]() { server.run_stdio(); });

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    server.stop();
    if (server_thread.joinable()) server_thread.join();

    std::string line;
    std::vector<json> responses;
    while (std::getline(mock_out, line)) {
        if (!line.empty()) responses.push_back(json::parse(line));
    }

    ASSERT_EQ(responses.size(), 1);
    EXPECT_EQ(responses[0]["id"], 99);
}

TEST_F(ServerIntegrationTest, AsyncToolCallAndGracefulExit) {
    mcp::Server server("AuraTest", "1.0");

    server.add_tool("echo", "Echo tool", json::object(), 
        [](const json& args, mcp::ToolContext&) { 
            return mcp::ToolResult::make_text(args.value("msg", "")); 
        }
    );

    mock_in << R"({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "method": "notifications/initialized", "params": {}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "id": 42, "method": "tools/call", "params": {"name": "echo", "arguments": {"msg": "hello"}}})" << "\n";

    std::thread server_thread([&server]() { server.run_stdio(); });

    std::this_thread::sleep_for(std::chrono::milliseconds(150)); // Чуть дольше, т.к. тулза асинхронная
    server.stop();
    if (server_thread.joinable()) server_thread.join();

    std::string line;
    bool found = false;
    while (std::getline(mock_out, line)) {
        if (line.empty()) continue;
        json resp = json::parse(line);
        if (resp.value("id", 0) == 42) {
            found = true;
            EXPECT_EQ(resp["result"]["content"][0]["text"], "hello");
        }
    }
    EXPECT_TRUE(found);
}

TEST_F(ServerIntegrationTest, AsyncMultiplexing_FastOvertakesSlow) {
    mcp::Server server("AuraTest", "1.0");

    // Инструмент 1: Имитирует долгий запрос в БД (спит 200мс)
    server.add_tool("slow_db_query", "Slow tool", json::object(), 
        [](const json&, mcp::ToolContext&) { 
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            return mcp::ToolResult::make_text("slow_done"); 
        }
    );

    // Инструмент 2: Выполняется мгновенно
    server.add_tool("fast_calc", "Fast tool", json::object(), 
        [](const json&, mcp::ToolContext&) { 
            return mcp::ToolResult::make_text("fast_done"); 
        }
    );

    mock_in << R"({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "method": "notifications/initialized", "params": {}})" << "\n";
    
    // Запускаем сначала медленный (id 100), затем три быстрых (id 101, 102, 103)
    mock_in << R"({"jsonrpc": "2.0", "id": 100, "method": "tools/call", "params": {"name": "slow_db_query"}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "id": 101, "method": "tools/call", "params": {"name": "fast_calc"}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "id": 102, "method": "tools/call", "params": {"name": "fast_calc"}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "id": 103, "method": "tools/call", "params": {"name": "fast_calc"}})" << "\n";

    std::thread server_thread([&server]() { server.run_stdio(); });

    // Ждем 300мс, чтобы медленный точно успел завершиться
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    server.stop();
    if (server_thread.joinable()) server_thread.join();

    std::string line;
    std::vector<int> completed_ids;
    
    while (std::getline(mock_out, line)) {
        if (line.empty()) continue;
        json resp = json::parse(line);
        if (resp.contains("id") && resp["id"].is_number_integer() && resp["id"] >= 100) {
            completed_ids.push_back(resp["id"].get<int>());
        }
    }

    ASSERT_EQ(completed_ids.size(), 4);
    // САМАЯ ГЛАВНАЯ ПРОВЕРКА: Быстрые запросы (101, 102, 103) должны вернуться РАНЬШЕ медленного (100)
    // Порядок среди быстрых может немного меняться из-за шедулера ОС, но 100 обязан быть последним!
    EXPECT_EQ(completed_ids.back(), 100); 
}

TEST_F(ServerIntegrationTest, StressTest_1000ConcurrentRequests) {
    mcp::Server server("AuraTest", "1.0");

    server.add_tool("ping_tool", "Just returns ok", json::object(), 
        [](const json&, mcp::ToolContext&) { 
            // Небольшая случайная задержка, чтобы потоки точно перемешались
            std::this_thread::sleep_for(std::chrono::microseconds(rand() % 100));
            return mcp::ToolResult::make_text("ok"); 
        }
    );

    mock_in << R"({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "method": "notifications/initialized", "params": {}})" << "\n";

    const int TOTAL_REQUESTS = 1000;
    
    // Генерируем 1000 JSON запросов
    for (int i = 0; i < TOTAL_REQUESTS; ++i) {
        json req = {
            {"jsonrpc", "2.0"},
            {"id", 1000 + i},
            {"method", "tools/call"},
            {"params", { {"name", "ping_tool"} }}
        };
        mock_in << req.dump() << "\n";
    }

    std::thread server_thread([&server]() { server.run_stdio(); });

    // Даем серверу секунду на то, чтобы пережевать 1000 потоков
    std::this_thread::sleep_for(std::chrono::seconds(1));
    server.stop();
    if (server_thread.joinable()) server_thread.join();

    std::string line;
    int successful_responses = 0;
    
    while (std::getline(mock_out, line)) {
        if (line.empty()) continue;
        
        // Если тут упадет исключение json::parse, значит транспорт склеил строки криво!
        ASSERT_NO_THROW({
            json resp = json::parse(line);
            if (resp.contains("id") && resp["id"].is_number_integer() && resp["id"] >= 1000) {
                successful_responses++;
                EXPECT_EQ(resp["result"]["content"][0]["text"], "ok");
            }
        });
    }

    // Проверяем, что ни один из 1000 запросов не потерялся
    EXPECT_EQ(successful_responses, TOTAL_REQUESTS);
}

TEST_F(ServerIntegrationTest, MassivePayload_MegabyteJson) {
    mcp::Server server("AuraTest", "1.0");

    // Инструмент считает длину переданного текста
    server.add_tool("count_chars", "Count characters", json::object(), 
        [](const json& args, mcp::ToolContext&) { 
            std::string text = args.value("text", "");
            return mcp::ToolResult::make_text(std::to_string(text.length())); 
        }
    );

    mock_in << R"({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})" << "\n";
    mock_in << R"({"jsonrpc": "2.0", "method": "notifications/initialized", "params": {}})" << "\n";

    // Создаем строку размером 5 Мегабайт
    std::string huge_text(5 * 1024 * 1024, 'A'); 

    json req = {
        {"jsonrpc", "2.0"},
        {"id", 42},
        {"method", "tools/call"},
        {"params", { 
            {"name", "count_chars"}, 
            {"arguments", { {"text", huge_text} }} 
        }}
    };
    
    mock_in << req.dump() << "\n";

    std::thread server_thread([&server]() { server.run_stdio(); });

    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    server.stop();
    if (server_thread.joinable()) server_thread.join();

    std::string line;
    bool found = false;
    while (std::getline(mock_out, line)) {
        if (line.empty()) continue;
        json resp = json::parse(line);
        if (resp.value("id", 0) == 42) {
            found = true;
            // Проверяем, что сервер успешно прочитал и обработал 5 МБ
            EXPECT_EQ(resp["result"]["content"][0]["text"], std::to_string(huge_text.length()));
        }
    }
    
    EXPECT_TRUE(found);
}