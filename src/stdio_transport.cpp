#include <mcp/stdio_transport.hpp>
#include <functional>
#include <iostream>
#include <istream>
#include <mutex>
#include <ostream>
#include <string>

namespace mcp {

StdioTransport::StdioTransport(std::istream& in, std::ostream& out) :
    in_stream_(in), out_stream_(out) {}

StdioTransport::~StdioTransport() {
    stop();
}

void StdioTransport::set_message_handler(std::function<void(const std::string&)> handler) {
    message_handler_ = std::move(handler);
}

void StdioTransport::start() {
    if (is_running_) return;
    is_running_ = true;

    reader_thread_ = std::thread(&StdioTransport::reader_loop, this);
}

void StdioTransport::stop() {
    if (!is_running_) return;
    is_running_ = false;

    if (reader_thread_.joinable()) {
        reader_thread_.join();
    }
}

void StdioTransport::reader_loop() {
    std::string line;

    while (is_running_ && std::getline(in_stream_, line)) {
        message_queue_.push(std::move(line));

        std::string msg_to_process;
        if (message_handler_ && message_queue_.wait_and_pop(msg_to_process)) {
            message_handler_(msg_to_process);
        }
    }
}

void StdioTransport::send(const std::string& message) {
    static std::mutex cout_mutex;
    std::lock_guard<std::mutex> lock(cout_mutex);

    out_stream_ << message << "\n";
    out_stream_.flush();
}

}