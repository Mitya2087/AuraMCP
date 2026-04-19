#pragma once

#include <string>
#include <variant>

#include <jsonrpc/jsonNotification.h>
#include <jsonrpc/jsonRequest.h>
#include <jsonrpc/jsonResponse.h>

namespace jsonrpc {

using JsonRpcMessage =
    std::variant<JsonRequest, JsonResponse, JsonNotification>;

class JsonRpcParser {
public:
  static JsonRpcMessage parse(const std::string &raw_json);
};

} // namespace jsonrpc
