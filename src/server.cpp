#include "jsonrpc/jsonRequest.h"
#include "mcp/router.hpp"
#include "mcp/stdio_transport.hpp"
#include <exception>
#include <mcp/server.hpp>
#include <iostream>
#include <csignal>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <thread>

namespace mcp {

Server* Server::instance_ = nullptr;

Server::Server(const std::string& name, const std::string& version)
    : transport_(std::cin, std::cout),
    router_(registry_, [this](const std::string& msg){
        transport_.send(msg);
    }) {
    instance_ = this;
}

Server::~Server() {
    instance_ = nullptr;
}

void Server::add_tool(std::string name, std::string description, 
                  nlohmann::json schema, ToolHandler handler) {
    registry_.register_tool(std::move(name), std::move(description), std::move(schema), std::move(handler));
}

void Server::handle_raw_message(const std::string& raw_msg) {
    try {
        nlohmann::json j = nlohmann::json::parse(raw_msg);

        if (j.contains("id")) {
            jsonrpc::JsonRequest req = j.get<jsonrpc::JsonRequest>();
            router_.handle_request(req);
        } else {
            std::string method = j.value("method", "");
            nlohmann::json params = j.value("params", nlohmann::json::object());
            router_.handle_notification(method, params);
        }
    } catch (const std::exception& e) {
        std::cerr << "Parse Error: " << e.what() << "\n";
    }
}

void Server::run_stdio() {
    std::signal(SIGINT, Server::signal_handler);
    std::signal(SIGTERM, Server::signal_handler);

    transport_.set_message_handler([this](const std::string& msg) {
        this->handle_raw_message(msg);
    });

    registry_.shrink_to_fit();

    running_ = true;
    transport_.start();

    while (running_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    transport_.stop();
}

void Server::stop() {
    running_ = false;
}

void Server::signal_handler(int signum) {
    if (instance_) {
        std::cerr << "\n[AuraMCP] Received signal " << signum << ". Shutting down gracefully...\n";
        instance_->stop();
    }
}

}