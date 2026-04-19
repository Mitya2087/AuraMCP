#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <variant>

struct JsonResponse {
  std::string jsonrpc = "2.0";
  std::variant<std::monostate, int64_t, std::string> id;
  nlohmann::json result = nullptr;
};

inline void to_json(nlohmann::json &json, const JsonResponse &obj) {
  json = {{"jsonrpc", obj.jsonrpc}, {"result", obj.result}};
  if (std::holds_alternative<int64_t>(obj.id)) {
    json["id"] = std::get<int64_t>(obj.id);
  } else if (std::holds_alternative<std::string>(obj.id)) {
    json["id"] = std::get<std::string>(obj.id);
  } else {
    json["id"] = nullptr;
  }
}

inline void from_json(const nlohmann::json &json, JsonResponse &obj) {
  obj.jsonrpc = json.value("jsonrpc", "2.0");
  if (json["id"].is_string()) {
    obj.id = json["id"].get<std::string>();
  } else if (json["id"].is_number_integer()) {
    obj.id = json["id"].get<int64_t>();
  } else {
    obj.id = std::monostate{};
  }
  if (json.contains("result")) {
    obj.result = json["result"];
  }
}