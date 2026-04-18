#pragma once

#include "transport.hpp"
#include "utils/thread_safe_queue.hpp"
#include <functional>
#include <istream>
#include <ostream>
#include <thread>
#include <atomic>

namespace mcp {

class StdioTransport : public ITransport {
    private:
    std::istream& in_stream_;
    std::ostream& out_stream_;

    std::function<void(const std::string&)> message_handler_;
    std::thread reader_thread_;
    std::atomic<bool> is_running_{false};

    ThreadSafeQueue<std::string> message_queue_;

    void reader_loop();

    public:
    StdioTransport(std::istream& in, std::ostream& out);
    ~StdioTransport() override;

    void start() override;
    void stop() override;
    void send(const std::string& message) override;
    void set_message_handler(std::function<void(const std::string&)> handler) override;
};

}