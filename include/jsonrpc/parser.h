#pragma once

#include <string>
#include <variant>
#include <vector>

#include <jsonrpc/jsonNotification.h>
#include <jsonrpc/jsonRequest.h>
#include <jsonrpc/jsonResponse.h>

namespace jsonrpc {

using JsonRpcMessage =
    std::variant<JsonRequest, JsonResponse, JsonNotification>;

class JsonRpcParser {
public:
  static std::vector<JsonRpcMessage> parse(const std::string &raw_json);

private:
  static JsonRpcMessage parseSingleObject(const nlohmann::json &json);
};

} // namespace jsonrpc
