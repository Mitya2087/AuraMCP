#pragma once

#include <jsonrpc/jsonException.h>
#include <jsonrpc/jsonId.h>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace jsonrpc {

struct JsonRequest {
  std::string jsonrpc = "2.0";
  jsonrpc::RpcId id;
  std::string method;
  std::optional<nlohmann::json> params;
};

inline void to_json(nlohmann::json &json, const JsonRequest &obj) {
  json = {{"jsonrpc", obj.jsonrpc}, {"method", obj.method}};
  to_json(json["id"], obj.id);
  if (obj.params) {
    json["params"] = *obj.params;
  }
}

inline void from_json(const nlohmann::json &json, JsonRequest &obj) {
  if (!json.contains("jsonrpc") || !json["jsonrpc"].is_string()) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing or invalid 'jsonrpc' field",
                           nlohmann::json{{"argument", "jsonrpc"}});
  }
  if (json["jsonrpc"].get<std::string>() != "2.0") {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Invalid jsonrpc version",
                           nlohmann::json{{"argument", "jsonrpc"}});
  }
  if (!json.contains("id")) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing required field 'id'",
                           nlohmann::json{{"argument", "id"}});
  }
  if (!json.contains("method") || !json["method"].is_string()) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing or invalid 'method' field",
                           nlohmann::json{{"argument", "method"}});
  }

  obj.jsonrpc = json["jsonrpc"];
  jsonrpc::from_json(json["id"], obj.id);
  obj.method = json["method"];
  if (json.contains("params")) {
    if (!json["params"].is_array() && !json["params"].is_object()) {
      throw JsonRpcException(RpcErrorCode::InvalidRequest,
                             "params MUST be Array or Object");
    }
    obj.params = json["params"];
  }
}

} // namespace jsonrpc