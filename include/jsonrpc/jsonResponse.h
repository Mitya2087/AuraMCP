#pragma once

#include <cstdint>
#include <jsonrpc/jsonException.h>
#include <jsonrpc/jsonId.h>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace jsonrpc {

struct ErrorInfo {
  int64_t code;
  std::string message;
  std::optional<nlohmann::json> data;
};

struct JsonResponse {
  std::string jsonrpc = "2.0";
  RpcId id;
  std::optional<nlohmann::json> result;
  std::optional<ErrorInfo> error;

  bool isError() const { return error.has_value(); }
  bool isSuccess() const { return result.has_value(); }
};

inline void to_json(nlohmann::json &json, const ErrorInfo &obj) {
  json = nlohmann::json{{"code", obj.code}, {"message", obj.message}};
  if (obj.data) {
    json["data"] = *obj.data;
  }
}

inline void from_json(const nlohmann::json &json, ErrorInfo &obj) {
  if (!json.contains("code")) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing required field 'code'",
                           nlohmann::json{{"argument", "code"}});
  }
  if (!json.contains("message")) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing required field 'message'",
                           nlohmann::json{{"argument", "message"}});
  }

  obj.code = json["code"];
  obj.message = json["message"];
  if (json.contains("data")) {
    obj.data = json["data"];
  }
}

inline void to_json(nlohmann::json &json, const JsonResponse &obj) {
  json = {{"jsonrpc", obj.jsonrpc}};
  to_json(json["id"], obj.id);
  if (obj.error) {
    to_json(json["error"], *obj.error);
  } else if (obj.result) {
    json["result"] = *obj.result;
  } else {
    json["result"] = nullptr;
  }
}

inline void from_json(const nlohmann::json &json, JsonResponse &obj) {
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

  bool has_result = json.contains("result");
  bool has_error = json.contains("error");

  if (!has_result && !has_error) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Response must contain 'result' or 'error'");
  }
  if (has_result && has_error) {
    throw JsonRpcException(
        RpcErrorCode::InvalidRequest,
        "Response MUST NOT contain both 'result' and 'error'");
  }

  obj.jsonrpc = json["jsonrpc"];
  jsonrpc::from_json(json["id"], obj.id);

  if (has_result) {
    obj.result = json["result"];
  }
  if (has_error) {
    obj.error = json["error"].get<ErrorInfo>();
  }
}

} // namespace jsonrpc