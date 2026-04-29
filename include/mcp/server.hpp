#pragma once

#include "tool_registry.hpp"
#include "resource_registry.hpp"
#include "prompt_registry.hpp"
#include "router.hpp"
#include "transport.hpp"
#include <string>
#include <memory>
#include <atomic>

namespace mcp {

class Server {
public:
    Server(std::string name, std::string version, std::shared_ptr<ITransport> transport);
    ~Server() = default;

    void run();
    void stop();

    void optimize_memory();

    void register_tool(std::string name, std::string description, nlohmann::json schema, ToolHandler handler);
    void register_resource(std::string uri, std::string name, std::string mimeType, std::string text);
    void register_prompt(std::string name, std::string desc, std::string text);
    
    ToolRegistry& get_tools();
    ResourceRegistry& get_resources();
    PromptRegistry& get_prompts();

private:
    std::string name_;
    std::string version_;
    std::shared_ptr<ITransport> transport_;
    
    ToolRegistry tools_;
    ResourceRegistry resources_;
    PromptRegistry prompts_;
    Router router_;

    std::atomic<bool> running_{false};
};

}