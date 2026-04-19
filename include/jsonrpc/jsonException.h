#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>

namespace jsonrpc {

enum class RpcErrorCode : int {
  ParseError = -32700,
  InvalidRequest = -32600,
  MethodNotFound = -32601,
  InvalidParams = -32602,
  InternalError = -32603,

  ServerErrorStart = -32000,
  ServerErrorEnd = -32099
};

class JsonRpcException : public std::runtime_error {
public:
  int code;
  std::optional<nlohmann::json> data;

  JsonRpcException(RpcErrorCode code, const std::string &message,
                   std::optional<nlohmann::json> error_data = std::nullopt)
      : std::runtime_error(message), code(static_cast<int>(code)),
        data(std::move(error_data)) {}

  JsonRpcException(int code, const std::string &message,
                   std::optional<nlohmann::json> error_data = std::nullopt)
      : std::runtime_error(message), code(code), data(std::move(error_data)) {}
};

} // namespace jsonrpc