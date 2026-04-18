#include "jsonrpc/parser.h"

#include <nlohmann/json.hpp>
#include <stdexcept>

namespace jsonrpc {

JsonRpcMessage JsonRpcParser::parse(const std::string &raw_json) {
  nlohmann::json json;
  try {
    json = nlohmann::json::parse(raw_json);
  } catch (...) {
    throw std::invalid_argument("Invalid JSON-RPC message");
  }

  if (json.contains("error")) {
    return json.get<JsonError>();
  } else if (json.contains("result")) {
    return json.get<JsonResponse>();
  } else if (json.contains("method")) {
    if (json.contains("id")) {
      return json.get<JsonRequest>();
    } else {
      return json.get<JsonNotification>();
    }
  }

  throw std::invalid_argument("Invalid JSON-RPC message");
}

} // namespace jsonrpc