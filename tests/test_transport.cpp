#include <gtest/gtest.h>
#include <mcp/stdio_transport.hpp>
#include <sstream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>

TEST(StdioTransportTest, ReadMessagesFromStream) {
    std::stringstream mock_in("{\"method\": \"tools/list\"}\n{\"method\": \"ping\"}\n");
    std::stringstream mock_out;
    
    mcp::StdioTransport transport(mock_in, mock_out);
    
    std::vector<std::string> received_messages;
    transport.set_message_handler([&received_messages](const std::string& msg) {
        received_messages.push_back(msg);
    });
    
    transport.start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    transport.stop();
    
    ASSERT_EQ(received_messages.size(), 2);
    EXPECT_EQ(received_messages[0], "{\"method\": \"tools/list\"}");
    EXPECT_EQ(received_messages[1], "{\"method\": \"ping\"}");
}

TEST(StdioTransportTest, WriteMessagesToStream) {
    std::stringstream mock_in;
    std::stringstream mock_out;
    
    mcp::StdioTransport transport(mock_in, mock_out);
    
    transport.send("{\"result\": \"success\"}");
    transport.send("{\"result\": \"ok\"}");
    
    EXPECT_EQ(mock_out.str(), "{\"result\": \"success\"}\n{\"result\": \"ok\"}\n");
}

TEST(StdioTransportTest, LifecycleStartStop) {
    std::stringstream mock_in;
    std::stringstream mock_out;
    mcp::StdioTransport transport(mock_in, mock_out);
    
    transport.start();
    transport.start(); 
    transport.stop();
    transport.stop();
    
    SUCCEED();
}

TEST(StdioTransportTest, ConcurrentSendThreadSafety) {
    std::stringstream mock_in;
    std::stringstream mock_out;
    mcp::StdioTransport transport(mock_in, mock_out);

    const int num_threads = 10;
    const int messages_per_thread = 100;
    std::vector<std::thread> sender_threads;

    // Запускаем толпу потоков, которые одновременно спамят в транспорт
    for (int i = 0; i < num_threads; ++i) {
        sender_threads.emplace_back([&transport, messages_per_thread, i]() {
            for (int j = 0; j < messages_per_thread; ++j) {
                transport.send("{\"id\": " + std::to_string(i) + "}");
            }
        });
    }

    for (auto& t : sender_threads) t.join();

    // Считаем количество отправленных строк (каждая должна заканчиваться на \n)
    std::string output = mock_out.str();
    size_t newlines = 0;
    for (char c : output) {
        if (c == '\n') newlines++;
    }

    // Проверяем, что ни одна строка не потерялась и переносы строк не склеились
    EXPECT_EQ(newlines, num_threads * messages_per_thread);
    
    // Проверяем, что нет кривых склеек (рядом стоящих закрывающих и открывающих скобок без \n)
    EXPECT_EQ(output.find("}{"), std::string::npos);
}

TEST(StdioTransportTest, HandleLargePayloads) {
    // LLM может прислать огромный кусок кода или текста. Транспорт не должен давиться.
    std::string huge_string(1024 * 1024, 'A'); // 1 Мегабайт символов 'A'
    std::stringstream mock_in("{\"method\": \"test\", \"params\": \"" + huge_string + "\"}\n");
    std::stringstream mock_out;
    
    mcp::StdioTransport transport(mock_in, mock_out);
    
    std::string received;
    transport.set_message_handler([&received](const std::string& msg) {
        received = msg;
    });
    
    transport.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    transport.stop();
    
    ASSERT_FALSE(received.empty());
    EXPECT_EQ(received.length(), huge_string.length() + 32); // 32 - это длина оболочки JSON
}