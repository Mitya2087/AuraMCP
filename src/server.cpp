#include "mcp/server.hpp"
#include <utility>

namespace mcp {

Server::Server(std::string name, std::string version, std::shared_ptr<ITransport> transport)
    : name_(std::move(name)), 
      version_(std::move(version)), 
      transport_(std::move(transport)), 
      router_(*this) {
    
    transport_->set_message_handler([this](const std::string& msg) {
        std::string response = router_.on_message(msg);
        if (!response.empty()) {
            transport_->send(response);
        }
    });
}

void Server::run() {
    running_ = true;
    optimize_memory();
    transport_->start();
}

void Server::stop() {
    running_ = false;
    transport_->stop();
}

void Server::optimize_memory() {
    tools_.shrink_to_fit();
    resources_.shrink_to_fit();
    prompts_.shrink_to_fit();
}

ToolRegistry& Server::get_tools() { 
    return tools_; 
}

ResourceRegistry& Server::get_resources() { 
    return resources_; 
}

PromptRegistry& Server::get_prompts() { 
    return prompts_; 
}

void Server::register_tool(std::string name, std::string description, nlohmann::json schema, ToolHandler handler) {
    tools_.register_tool(std::move(name), std::move(description), std::move(schema), std::move(handler));
}
void Server::register_resource(std::string uri, std::string name, std::string mimeType, std::string text) {
    resources_.register_resource(std::move(uri), std::move(name), std::move(mimeType), std::move(text));
}
void Server::register_prompt(std::string name, std::string desc, std::string text) {
    prompts_.register_prompt(move(name), std::move(desc), std::move(text));
}

}