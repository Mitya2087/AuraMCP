#pragma once
#include <string>
#include <functional>

namespace mcp { 

class ITransport {
   public:
    virtual ~ITransport() = default;

    virtual void start() = 0;

    virtual void stop() = 0;

    virtual void send(const std::string& message) = 0;

    virtual void set_message_handler(std::function<void(const std::string&)> handler) = 0;
};

}