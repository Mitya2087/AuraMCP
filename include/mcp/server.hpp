#pragma once

#include "tool_registry.hpp"
#include "router.hpp"
#include "stdio_transport.hpp"
#include "jsonrpc/jsonRequest.h"
#include <string>
#include <atomic>

namespace mcp {

class Server {
public:
    Server(const std::string& name, const std::string& version);
    ~Server();

    void add_tool(std::string name, std::string description, 
                  nlohmann::json schema, ToolHandler handler);
    
    void run_stdio();

    void stop();
    
private:
    ToolRegistry registry_;
    StdioTransport transport_;
    Router router_;

    std::atomic<bool> running_{false};

    static Server* instance_;
    static void signal_handler(int signum);

    void handle_raw_message(const std::string& raw_msg);
};

}