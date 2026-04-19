#include <jsonrpc/parser.h>

#include <jsonrpc/jsonException.h>
#include <nlohmann/json.hpp>

namespace jsonrpc {

JsonRpcMessage JsonRpcParser::parse(const std::string &raw_json) {
  nlohmann::json json;
  try {
    json = nlohmann::json::parse(raw_json);
  } catch (const nlohmann::json::parse_error &e) {
    throw JsonRpcException(RpcErrorCode::ParseError,
                           std::string("Parse error: ") + e.what());
  }

  // TODO: Batch requests
  if (json.is_array()) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Batch requests are not supported");
  }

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