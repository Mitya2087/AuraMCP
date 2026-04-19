#include <jsonrpc/parser.h>

#include <jsonrpc/jsonException.h>
#include <nlohmann/json.hpp>

namespace jsonrpc {

std::vector<JsonRpcMessage> JsonRpcParser::parse(const std::string &raw_json) {
  nlohmann::json json;
  try {
    json = nlohmann::json::parse(raw_json);
  } catch (const nlohmann::json::parse_error &e) {
    throw JsonRpcException(RpcErrorCode::ParseError,
                           std::string("Parse error: ") + e.what());
  }

  std::vector<JsonRpcMessage> messages;

  if (json.is_array()) {
    if (json.empty()) {
      throw JsonRpcException(RpcErrorCode::InvalidRequest,
                             "Batch Array cannot be empty");
    }

    messages.reserve(json.size());

    for (const auto &item : json) {
      if (!item.is_object()) {
        JsonResponse error_response;
        error_response.id = std::monostate{};
        error_response.error = ErrorInfo{
            -32600, "Invalid Request: element in batch is not a json object",
            std::nullopt};
        messages.push_back(std::move(error_response));
        continue;
      }
      try {
        messages.push_back(parseSingleObject(item));
      } catch (const JsonRpcException &e) {
        JsonResponse error_response;
        if (item.contains("id")) {
          try {
            from_json(item["id"], error_response.id);
          } catch (...) {
            error_response.id = std::monostate{};
          }
        } else {
          error_response.id = std::monostate{};
        }
        error_response.error =
            ErrorInfo{.code = e.code, .message = e.what(), .data = e.data};
        messages.push_back(std::move(error_response));
      }
    }
    return messages;
  } else if (json.is_object()) {
    messages.push_back(parseSingleObject(json));
  } else {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "JSON-RPC message must be an Object or an Array");
  }

  return messages;
}

JsonRpcMessage JsonRpcParser::parseSingleObject(const nlohmann::json &json) {
  if (!json.is_object()) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "JSON-RPC message must be a JSON Object");
  }

  if (json.contains("result") || json.contains("error")) {
    return json.get<JsonResponse>();
  } else if (json.contains("method")) {
    if (json.contains("id")) {
      return json.get<JsonRequest>();
    } else {
      return json.get<JsonNotification>();
    }
  }

  throw JsonRpcException(RpcErrorCode::InvalidRequest,
                         "Invalid JSON-RPC message structure");
}

} // namespace jsonrpc