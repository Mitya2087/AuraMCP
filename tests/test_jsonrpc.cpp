#include <gtest/gtest.h>

#include <jsonrpc/jsonException.h>
#include <jsonrpc/parser.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace jsonrpc;

// ============================================================================
// §4 Request Object
// ============================================================================

TEST(RequestTest, ValidRequestWithPositionalParams) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "subtract", "params": [42, 23], "id": 1})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.jsonrpc, "2.0");
  EXPECT_EQ(req.method, "subtract");
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 1);
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_array());
  EXPECT_EQ((*req.params)[0], 42);
  EXPECT_EQ((*req.params)[1], 23);
}

TEST(RequestTest, ValidRequestWithNamedParams) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "subtract", "params": {"subtrahend": 23, "minuend": 42}, "id": 3})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "subtract");
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_object());
  EXPECT_EQ((*req.params)["subtrahend"], 23);
  EXPECT_EQ((*req.params)["minuend"], 42);
}

TEST(RequestTest, ValidRequestWithoutParams) {
  std::string raw = R"({"jsonrpc": "2.0", "method": "get_data", "id": "9"})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "get_data");
  EXPECT_FALSE(req.params.has_value());
  ASSERT_TRUE(std::holds_alternative<std::string>(req.id));
  EXPECT_EQ(std::get<std::string>(req.id), "9");
}

TEST(RequestTest, RequestWithStringId) {
  std::string raw =
      R"({"jsonrpc": "2.0", "id": "uuid-1234-5678", "method": "tools/call", "params": {}})";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<std::string>(req.id));
  EXPECT_EQ(std::get<std::string>(req.id), "uuid-1234-5678");
}

TEST(RequestTest, RequestWithIntegerId) {
  std::string raw =
      R"({"jsonrpc": "2.0", "id": 42, "method": "test", "params": []})";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 42);
}

TEST(RequestTest, RequestWithNullId) {
  std::string raw = R"({"jsonrpc": "2.0", "id": null, "method": "test"})";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<std::monostate>(req.id));
}

TEST(RequestTest, RequestWithDeeplyNestedParams) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "id": 42,
    "method": "configure",
    "params": {
      "settings": {
        "features": ["auto-save", "dark-mode"],
        "threshold": 0.95
      }
    }
  })";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(req.params.has_value());
  auto params_obj = req.params.value();
  ASSERT_TRUE(params_obj.contains("settings"));
  EXPECT_EQ(params_obj["settings"]["threshold"].get<double>(), 0.95);
  EXPECT_EQ(params_obj["settings"]["features"][1].get<std::string>(),
            "dark-mode");
}

// --- Invalid Request cases ---

TEST(RequestTest, MissingJsonrpcField) {
  json j = {{"method", "test"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, WrongJsonrpcVersion) {
  json j = {{"jsonrpc", "1.0"}, {"method", "test"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, JsonrpcNotAString) {
  json j = {{"jsonrpc", 2}, {"method", "test"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, MissingMethodField) {
  json j = {{"jsonrpc", "2.0"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, MethodNotAString) {
  json j = {{"jsonrpc", "2.0"}, {"method", 42}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, MissingIdField) {
  // Without 'id' it would be a notification, but from_json<JsonRequest>
  // requires it
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, IdWithInvalidType_Boolean) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", true}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, IdWithInvalidType_Array) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", json::array({1, 2})}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, IdWithInvalidType_Object) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", json::object({{"a", 1}})}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

// §4.2 params MUST be Array or Object
TEST(RequestTest, ParamsAsString_Rejected) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", 1}, {"params", "invalid"}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, ParamsAsNumber_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", 1}, {"params", 42}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, ParamsAsBoolean_Rejected) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", 1}, {"params", true}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

// ============================================================================
// §4.1 Notification
// ============================================================================

TEST(NotificationTest, ValidNotificationWithParams) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "update", "params": [1, 2, 3, 4, 5]})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(msg));
  auto notif = std::get<JsonNotification>(msg);
  EXPECT_EQ(notif.method, "update");
  ASSERT_TRUE(notif.params.has_value());
  EXPECT_TRUE(notif.params->is_array());
  EXPECT_EQ(notif.params->size(), 5u);
}

TEST(NotificationTest, ValidNotificationWithoutParams) {
  std::string raw = R"({"jsonrpc": "2.0", "method": "foobar"})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(msg));
  auto notif = std::get<JsonNotification>(msg);
  EXPECT_EQ(notif.method, "foobar");
  EXPECT_FALSE(notif.params.has_value());
}

TEST(NotificationTest, NotificationHasNoId) {
  // A message with method but no id → Notification
  std::string raw = R"({"jsonrpc": "2.0", "method": "notify"})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(msg));
  EXPECT_FALSE(std::holds_alternative<JsonRequest>(msg));
}

TEST(NotificationTest, MissingJsonrpc) {
  json j = {{"method", "test"}};
  EXPECT_THROW(j.get<JsonNotification>(), JsonRpcException);
}

TEST(NotificationTest, MissingMethod) {
  json j = {{"jsonrpc", "2.0"}};
  EXPECT_THROW(j.get<JsonNotification>(), JsonRpcException);
}

TEST(NotificationTest, ParamsInvalidType) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"params", "string"}};
  EXPECT_THROW(j.get<JsonNotification>(), JsonRpcException);
}

// ============================================================================
// §5 Response Object (unified: success + error)
// ============================================================================

TEST(ResponseTest, SuccessResponse) {
  std::string raw = R"({"jsonrpc": "2.0", "result": 19, "id": 1})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isSuccess());
  EXPECT_FALSE(resp.isError());
  ASSERT_TRUE(resp.result.has_value());
  EXPECT_EQ(*resp.result, 19);
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 1);
}

TEST(ResponseTest, SuccessResponseWithComplexResult) {
  std::string raw = R"({"jsonrpc": "2.0", "result": ["hello", 5], "id": "9"})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isSuccess());
  ASSERT_TRUE(resp.result->is_array());
  EXPECT_EQ((*resp.result)[0], "hello");
  EXPECT_EQ((*resp.result)[1], 5);
}

TEST(ResponseTest, SuccessResponseWithNullResult) {
  std::string raw = R"({"jsonrpc": "2.0", "result": null, "id": 1})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isSuccess());
  ASSERT_TRUE(resp.result.has_value());
  EXPECT_TRUE(resp.result->is_null());
}

TEST(ResponseTest, ErrorResponse_MethodNotFound) {
  std::string raw =
      R"({"jsonrpc": "2.0", "error": {"code": -32601, "message": "Method not found"}, "id": "1"})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
  EXPECT_FALSE(resp.isSuccess());
  ASSERT_TRUE(resp.error.has_value());
  EXPECT_EQ(resp.error->code, -32601);
  EXPECT_EQ(resp.error->message, "Method not found");
  EXPECT_FALSE(resp.error->data.has_value());
  ASSERT_TRUE(std::holds_alternative<std::string>(resp.id));
  EXPECT_EQ(std::get<std::string>(resp.id), "1");
}

TEST(ResponseTest, ErrorResponse_ParseError_NullId) {
  std::string raw =
      R"({"jsonrpc": "2.0", "error": {"code": -32700, "message": "Parse error"}, "id": null})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
  EXPECT_EQ(resp.error->code, -32700);
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(ResponseTest, ErrorResponseWithData) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "error": {"code": -32602, "message": "Invalid params", "data": {"details": "missing 'name'"}},
    "id": 5
  })";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  ASSERT_TRUE(resp.error->data.has_value());
  EXPECT_EQ((*resp.error->data)["details"], "missing 'name'");
}

TEST(ResponseTest, ErrorResponseWithNullData) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "error": {"code": -32600, "message": "Invalid Request", "data": null},
    "id": null
  })";
  json j = json::parse(raw);
  JsonResponse resp = j.get<JsonResponse>();
  ASSERT_TRUE(resp.error->data.has_value());
  EXPECT_TRUE(resp.error->data->is_null());
}

// §5: result and error MUST NOT both be present
TEST(ResponseTest, BothResultAndError_Rejected) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "result": 42,
    "error": {"code": -1, "message": "something"},
    "id": 1
  })";
  // For a single object (not batch), parseSingleObject exception propagates
  EXPECT_THROW(JsonRpcParser::parse(raw), JsonRpcException);

  // Also verify directly via from_json
  json j = json::parse(raw);
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

// §5: either result or error MUST be present
TEST(ResponseTest, NeitherResultNorError_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

TEST(ResponseTest, MissingId_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"result", 42}};
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

TEST(ResponseTest, InvalidIdType_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"result", 42}, {"id", true}};
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

// ============================================================================
// §5.1 Error Object
// ============================================================================

TEST(ErrorInfoTest, ValidErrorInfo) {
  json j = {{"code", -32600}, {"message", "Invalid Request"}};
  ErrorInfo info = j.get<ErrorInfo>();
  EXPECT_EQ(info.code, -32600);
  EXPECT_EQ(info.message, "Invalid Request");
  EXPECT_FALSE(info.data.has_value());
}

TEST(ErrorInfoTest, ErrorInfoWithData) {
  json j = {{"code", -32602},
            {"message", "Invalid params"},
            {"data", {{"arg", "foo"}}}};
  ErrorInfo info = j.get<ErrorInfo>();
  EXPECT_TRUE(info.data.has_value());
  EXPECT_EQ((*info.data)["arg"], "foo");
}

TEST(ErrorInfoTest, MissingCode_Rejected) {
  json j = {{"message", "some error"}};
  EXPECT_THROW(j.get<ErrorInfo>(), JsonRpcException);
}

TEST(ErrorInfoTest, MissingMessage_Rejected) {
  json j = {{"code", -32600}};
  EXPECT_THROW(j.get<ErrorInfo>(), JsonRpcException);
}

// ============================================================================
// Serialization (to_json) round-trip
// ============================================================================

TEST(SerializationTest, RequestRoundTrip) {
  JsonRequest req;
  req.jsonrpc = "2.0";
  req.id = int64_t(1);
  req.method = "subtract";
  req.params = json::array({42, 23});

  json j = req;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["method"], "subtract");
  EXPECT_EQ(j["id"], 1);
  EXPECT_EQ(j["params"], json::array({42, 23}));

  // Round-trip
  JsonRequest req2 = j.get<JsonRequest>();
  EXPECT_EQ(req2.method, req.method);
  EXPECT_EQ(std::get<int64_t>(req2.id), std::get<int64_t>(req.id));
}

TEST(SerializationTest, NotificationRoundTrip) {
  JsonNotification notif;
  notif.method = "update";
  notif.params = json::array({1, 2, 3});

  json j = notif;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["method"], "update");
  EXPECT_TRUE(j.contains("params"));
  EXPECT_FALSE(j.contains("id"));

  JsonNotification notif2 = j.get<JsonNotification>();
  EXPECT_EQ(notif2.method, notif.method);
}

TEST(SerializationTest, NotificationSerializationOmitsParams) {
  JsonNotification notif;
  notif.method = "ping";
  // params not set

  json j = notif;
  EXPECT_FALSE(j.contains("params"));
}

TEST(SerializationTest, SuccessResponseRoundTrip) {
  JsonResponse resp;
  resp.id = std::string("abc");
  resp.result = json(42);

  json j = resp;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["id"], "abc");
  EXPECT_EQ(j["result"], 42);
  EXPECT_FALSE(j.contains("error"));

  JsonResponse resp2 = j.get<JsonResponse>();
  EXPECT_TRUE(resp2.isSuccess());
  EXPECT_EQ(*resp2.result, 42);
}

TEST(SerializationTest, ErrorResponseRoundTrip) {
  JsonResponse resp;
  resp.id = int64_t(1);
  resp.error = ErrorInfo{-32601, "Method not found", std::nullopt};

  json j = resp;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["id"], 1);
  EXPECT_TRUE(j.contains("error"));
  EXPECT_EQ(j["error"]["code"], -32601);
  EXPECT_EQ(j["error"]["message"], "Method not found");
  EXPECT_FALSE(j.contains("result"));

  JsonResponse resp2 = j.get<JsonResponse>();
  EXPECT_TRUE(resp2.isError());
  EXPECT_EQ(resp2.error->code, -32601);
}

TEST(SerializationTest, ErrorResponseWithDataRoundTrip) {
  JsonResponse resp;
  resp.id = std::monostate{};
  resp.error = ErrorInfo{-32700, "Parse error", json({{"trace", "line 5"}})};

  json j = resp;
  EXPECT_TRUE(j["id"].is_null());
  EXPECT_TRUE(j["error"].contains("data"));
  EXPECT_EQ(j["error"]["data"]["trace"], "line 5");
}

TEST(SerializationTest, ResponseWithNullIdSerializes) {
  JsonResponse resp;
  resp.id = std::monostate{};
  resp.result = json(nullptr);

  json j = resp;
  EXPECT_TRUE(j.contains("id"));
  EXPECT_TRUE(j["id"].is_null());
}

// ============================================================================
// Parser-level tests
// ============================================================================

TEST(ParserTest, ParseInvalidJson) {
  EXPECT_THROW(
      {
        try {
          JsonRpcParser::parse("{invalid json");
        } catch (const JsonRpcException &e) {
          EXPECT_EQ(e.code, static_cast<int>(RpcErrorCode::ParseError));
          throw;
        }
      },
      JsonRpcException);
}

TEST(ParserTest, ParseNonObject_Number) {
  EXPECT_THROW(
      {
        try {
          JsonRpcParser::parse("42");
        } catch (const JsonRpcException &e) {
          EXPECT_EQ(e.code, static_cast<int>(RpcErrorCode::InvalidRequest));
          throw;
        }
      },
      JsonRpcException);
}

TEST(ParserTest, ParseNonObject_String) {
  EXPECT_THROW(JsonRpcParser::parse("\"hello\""), JsonRpcException);
}

TEST(ParserTest, ParseNonObject_Boolean) {
  EXPECT_THROW(JsonRpcParser::parse("true"), JsonRpcException);
}

TEST(ParserTest, ParseNonObject_Null) {
  EXPECT_THROW(JsonRpcParser::parse("null"), JsonRpcException);
}

TEST(ParserTest, ParseEmptyObject) {
  EXPECT_THROW(JsonRpcParser::parse("{}"), JsonRpcException);
}

TEST(ParserTest, ParseObjectWithOnlyJsonrpc) {
  EXPECT_THROW(JsonRpcParser::parse(R"({"jsonrpc": "2.0"})"), JsonRpcException);
}

// §6 Batch
TEST(BatchTest, ValidBatch_RequestAndNotification) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "sum", "params": [1,2,4], "id": "1"},
    {"jsonrpc": "2.0", "method": "notify_hello", "params": [7]}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 2u);

  // First element: Request
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
  auto req = std::get<JsonRequest>(messages[0]);
  EXPECT_EQ(req.method, "sum");
  ASSERT_TRUE(std::holds_alternative<std::string>(req.id));
  EXPECT_EQ(std::get<std::string>(req.id), "1");

  // Second element: Notification
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(messages[1]));
  auto notif = std::get<JsonNotification>(messages[1]);
  EXPECT_EQ(notif.method, "notify_hello");
}

TEST(BatchTest, EmptyBatchArray_Rejected) {
  EXPECT_THROW(JsonRpcParser::parse("[]"), JsonRpcException);
}

TEST(BatchTest, InvalidBatchElements_ProduceErrorResponses) {
  // Non-object elements in batch produce inline error responses
  auto messages = JsonRpcParser::parse("[1, 2, 3]");
  ASSERT_EQ(messages.size(), 3u);
  for (const auto& msg : messages) {
    ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
    auto resp = std::get<JsonResponse>(msg);
    EXPECT_TRUE(resp.isError());
    EXPECT_EQ(resp.error->code, -32600);
    ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
  }
}

TEST(BatchTest, MixedValidAndInvalidElements) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "sum", "params": [1,2], "id": 1},
    42,
    {"jsonrpc": "2.0", "method": "notify", "params": [7]},
    "invalid",
    {"jsonrpc": "2.0", "method": "get_data", "id": 2}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 5u);

  // Element 0: valid request
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
  EXPECT_EQ(std::get<JsonRequest>(messages[0]).method, "sum");

  // Element 1: invalid (not an object) → error response
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[1]));
  EXPECT_TRUE(std::get<JsonResponse>(messages[1]).isError());
  EXPECT_EQ(std::get<JsonResponse>(messages[1]).error->code, -32600);

  // Element 2: valid notification
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(messages[2]));
  EXPECT_EQ(std::get<JsonNotification>(messages[2]).method, "notify");

  // Element 3: invalid (not an object) → error response
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[3]));
  EXPECT_TRUE(std::get<JsonResponse>(messages[3]).isError());

  // Element 4: valid request
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[4]));
  EXPECT_EQ(std::get<JsonRequest>(messages[4]).method, "get_data");
}

TEST(BatchTest, BatchWithInvalidJsonRpcObject_ProducesErrorWithId) {
  // An object that has "id" but is otherwise invalid should produce
  // an error response preserving the id
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test", "id": 99}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  // The id from the invalid request should be preserved
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 99);
}

TEST(BatchTest, SingleElementBatch) {
  std::string raw =
      R"([{"jsonrpc": "2.0", "method": "test", "id": 1}])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
}

// --- §6: Non-object element types produce error responses ---

TEST(BatchTest, NonObjectElement_Null) {
  auto messages = JsonRpcParser::parse("[null]");
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  EXPECT_EQ(resp.error->code, -32600);
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(BatchTest, NonObjectElement_Boolean) {
  auto messages = JsonRpcParser::parse("[true, false]");
  ASSERT_EQ(messages.size(), 2u);
  for (const auto& msg : messages) {
    ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
    EXPECT_EQ(std::get<JsonResponse>(msg).error->code, -32600);
  }
}

TEST(BatchTest, NonObjectElement_String) {
  auto messages = JsonRpcParser::parse(R"(["hello"])");
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  EXPECT_EQ(std::get<JsonResponse>(messages[0]).error->code, -32600);
}

TEST(BatchTest, NonObjectElement_NestedArray) {
  auto messages = JsonRpcParser::parse("[[1, 2]]");
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  EXPECT_EQ(std::get<JsonResponse>(messages[0]).error->code, -32600);
}

TEST(BatchTest, NonObjectElement_ErrorMessageContent) {
  auto messages = JsonRpcParser::parse("[42]");
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.error->message.find("not a json object") !=
              std::string::npos);
}

// --- §6: Invalid JSON-RPC objects in batch produce error responses ---

TEST(BatchTest, BatchWithEmptyObject) {
  // {} has no method/result/error → parseSingleObject throws
  auto messages =
      JsonRpcParser::parse(R"([{}])");
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  // Empty object has no "id" → null id
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(BatchTest, BatchWithMissingJsonrpcVersion) {
  std::string raw = R"([
    {"method": "test", "id": 5}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  // id should be preserved from the invalid request
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 5);
}

TEST(BatchTest, BatchWithMissingMethod) {
  // Object with only "jsonrpc" → no method/result/error → Invalid structure
  std::string raw = R"([
    {"jsonrpc": "2.0", "id": 10}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 10);
}

TEST(BatchTest, BatchWithMethodNotAString) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": 42, "id": 3}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 3);
}

// --- Id preservation in batch error responses ---

TEST(BatchTest, ErrorPreservesStringId) {
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test", "id": "abc-123"}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<std::string>(resp.id));
  EXPECT_EQ(std::get<std::string>(resp.id), "abc-123");
}

TEST(BatchTest, ErrorPreservesNullId) {
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test", "id": null}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(BatchTest, ErrorWithInvalidIdType_FallsBackToNull) {
  // If "id" is present but has an invalid type (boolean),
  // from_json for RpcId throws → catch(...) sets id to monostate
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test", "id": true}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(BatchTest, ErrorWithInvalidIdType_Array_FallsBackToNull) {
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test", "id": [1, 2]}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(BatchTest, ErrorWithInvalidIdType_Object_FallsBackToNull) {
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test", "id": {"nested": 1}}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(BatchTest, ErrorWithNoId_SetsNullId) {
  // Object without "id" field → error response gets null id
  std::string raw = R"([
    {"jsonrpc": "1.0", "method": "test"}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

// --- Batch with error.data propagation ---

TEST(BatchTest, ErrorResponseContainsExceptionData) {
  // from_json for Request throws with data when "id" has invalid type
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "test", "id": true}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  // The JsonRpcException for invalid id type may carry data
  EXPECT_EQ(resp.error->code, static_cast<int>(RpcErrorCode::InvalidRequest));
}

// --- Batch with invalid params ---

TEST(BatchTest, BatchElementWithInvalidParams) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "test", "id": 1, "params": "invalid"}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 1);
}

// --- Batch with both result and error in one element ---

TEST(BatchTest, BatchElementWithBothResultAndError) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "result": 42, "error": {"code": -1, "message": "err"}, "id": 7}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  // parseSingleObject routes to Response → from_json throws → caught as error
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 7);
}

// --- Batch with only notifications ---

TEST(BatchTest, BatchWithAllNotifications) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "notify_1", "params": [1]},
    {"jsonrpc": "2.0", "method": "notify_2"},
    {"jsonrpc": "2.0", "method": "notify_3", "params": {"key": "value"}}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 3u);
  for (const auto& msg : messages) {
    ASSERT_TRUE(std::holds_alternative<JsonNotification>(msg));
  }
  EXPECT_EQ(std::get<JsonNotification>(messages[0]).method, "notify_1");
  EXPECT_EQ(std::get<JsonNotification>(messages[1]).method, "notify_2");
  EXPECT_EQ(std::get<JsonNotification>(messages[2]).method, "notify_3");
}

// --- Batch with only responses ---

TEST(BatchTest, BatchWithAllResponses) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "result": 7, "id": 1},
    {"jsonrpc": "2.0", "error": {"code": -32601, "message": "Method not found"}, "id": 2},
    {"jsonrpc": "2.0", "result": null, "id": 3}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 3u);

  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  EXPECT_TRUE(std::get<JsonResponse>(messages[0]).isSuccess());
  EXPECT_EQ(*std::get<JsonResponse>(messages[0]).result, 7);

  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[1]));
  EXPECT_TRUE(std::get<JsonResponse>(messages[1]).isError());
  EXPECT_EQ(std::get<JsonResponse>(messages[1]).error->code, -32601);

  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[2]));
  EXPECT_TRUE(std::get<JsonResponse>(messages[2]).isSuccess());
  EXPECT_TRUE(std::get<JsonResponse>(messages[2]).result->is_null());
}

// --- Batch preserves element order ---

TEST(BatchTest, PreservesElementOrder) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "a", "id": 1},
    {"jsonrpc": "2.0", "method": "b", "id": 2},
    {"jsonrpc": "2.0", "method": "c", "id": 3},
    {"jsonrpc": "2.0", "method": "d", "id": 4}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 4u);
  EXPECT_EQ(std::get<JsonRequest>(messages[0]).method, "a");
  EXPECT_EQ(std::get<JsonRequest>(messages[1]).method, "b");
  EXPECT_EQ(std::get<JsonRequest>(messages[2]).method, "c");
  EXPECT_EQ(std::get<JsonRequest>(messages[3]).method, "d");
}

// --- Batch with mixed message types (Request, Notification, Response) ---

TEST(BatchTest, MixedMessageTypes_RequestNotificationResponse) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "call", "id": 1},
    {"jsonrpc": "2.0", "method": "notify"},
    {"jsonrpc": "2.0", "result": "ok", "id": 2}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 3u);
  EXPECT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(messages[1]));
  EXPECT_TRUE(std::holds_alternative<JsonResponse>(messages[2]));
}

// --- Batch with various valid id types ---

TEST(BatchTest, MixedIdTypes) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "a", "id": 1},
    {"jsonrpc": "2.0", "method": "b", "id": "uuid-42"},
    {"jsonrpc": "2.0", "method": "c", "id": null}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 3u);

  auto& req1 = std::get<JsonRequest>(messages[0]);
  ASSERT_TRUE(std::holds_alternative<int64_t>(req1.id));
  EXPECT_EQ(std::get<int64_t>(req1.id), 1);

  auto& req2 = std::get<JsonRequest>(messages[1]);
  ASSERT_TRUE(std::holds_alternative<std::string>(req2.id));
  EXPECT_EQ(std::get<std::string>(req2.id), "uuid-42");

  auto& req3 = std::get<JsonRequest>(messages[2]);
  ASSERT_TRUE(std::holds_alternative<std::monostate>(req3.id));
}

// --- Large batch ---

TEST(BatchTest, LargeBatch) {
  // Build a batch of 100 requests
  json batch = json::array();
  for (int i = 0; i < 100; ++i) {
    batch.push_back(
        {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", i}});
  }
  auto messages = JsonRpcParser::parse(batch.dump());
  ASSERT_EQ(messages.size(), 100u);
  for (int i = 0; i < 100; ++i) {
    ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[i]));
    EXPECT_EQ(std::get<int64_t>(std::get<JsonRequest>(messages[i]).id), i);
  }
}

// --- Empty batch throws with correct error code ---

TEST(BatchTest, EmptyBatchArray_ErrorCode) {
  EXPECT_THROW(
      {
        try {
          JsonRpcParser::parse("[]");
        } catch (const JsonRpcException& e) {
          EXPECT_EQ(e.code, static_cast<int>(RpcErrorCode::InvalidRequest));
          EXPECT_TRUE(std::string(e.what()).find("empty") !=
                      std::string::npos);
          throw;
        }
      },
      JsonRpcException);
}

// --- §7 Spec examples: rpc call Batch ---

TEST(BatchTest, SpecExample_BatchCall) {
  // Based on JSON-RPC 2.0 §7 example: rpc call Batch
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "sum", "params": [1,2,4], "id": "1"},
    {"jsonrpc": "2.0", "method": "notify_hello", "params": [7]},
    {"jsonrpc": "2.0", "method": "subtract", "params": [42,23], "id": "2"},
    {"foo": "boo"},
    {"jsonrpc": "2.0", "method": "foo.get", "params": {"name": "myself"}, "id": "5"},
    {"jsonrpc": "2.0", "method": "get_data", "id": "9"}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 6u);

  // 1: Request "sum"
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
  EXPECT_EQ(std::get<JsonRequest>(messages[0]).method, "sum");
  EXPECT_EQ(std::get<std::string>(std::get<JsonRequest>(messages[0]).id), "1");

  // 2: Notification "notify_hello"
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(messages[1]));
  EXPECT_EQ(std::get<JsonNotification>(messages[1]).method, "notify_hello");

  // 3: Request "subtract"
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[2]));
  EXPECT_EQ(std::get<JsonRequest>(messages[2]).method, "subtract");

  // 4: {"foo": "boo"} — invalid JSON-RPC object → error response
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(messages[3]));
  auto resp = std::get<JsonResponse>(messages[3]);
  EXPECT_TRUE(resp.isError());
  // No "id" in the invalid object → null id
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));

  // 5: Request "foo.get"
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[4]));
  EXPECT_EQ(std::get<JsonRequest>(messages[4]).method, "foo.get");

  // 6: Request "get_data"
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[5]));
  EXPECT_EQ(std::get<JsonRequest>(messages[5]).method, "get_data");
}

TEST(BatchTest, SpecExample_BatchAllNotifications) {
  // §7 example: rpc call Batch (all notifications)
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "notify_sum", "params": [1,2,4]},
    {"jsonrpc": "2.0", "method": "notify_hello", "params": [7]}
  ])";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 2u);
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(messages[0]));
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(messages[1]));
}

// ============================================================================
// Spec examples (§7) — full integration tests
// ============================================================================

TEST(SpecExamplesTest, RpcCallWithPositionalParams) {
  auto messages = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "method": "subtract", "params": [42, 23], "id": 1})");
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "subtract");
  EXPECT_EQ(std::get<int64_t>(req.id), 1);
}

TEST(SpecExamplesTest, RpcCallWithNamedParams) {
  auto messages = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "method": "subtract", "params": {"subtrahend": 23, "minuend": 42}, "id": 3})");
  ASSERT_EQ(messages.size(), 1u);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
}

TEST(SpecExamplesTest, Notification) {
  auto messages1 = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "method": "update", "params": [1,2,3,4,5]})");
  ASSERT_EQ(messages1.size(), 1u);
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(messages1[0]));

  auto messages2 = JsonRpcParser::parse(R"({"jsonrpc": "2.0", "method": "foobar"})");
  ASSERT_EQ(messages2.size(), 1u);
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(messages2[0]));
}

TEST(SpecExamplesTest, NonExistentMethod_Response) {
  auto messages = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -32601, "message": "Method not found"}, "id": "1"})");
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
  EXPECT_EQ(resp.error->code, -32601);
}

TEST(SpecExamplesTest, InvalidJson_ErrorResponse) {
  // Parsing of the error response for invalid JSON
  auto messages = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -32700, "message": "Parse error"}, "id": null})");
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_EQ(resp.error->code, -32700);
  EXPECT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(SpecExamplesTest, InvalidRequest_ErrorResponse) {
  auto messages = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -32600, "message": "Invalid Request"}, "id": null})");
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_EQ(resp.error->code, -32600);
}

// ============================================================================
// Predefined error codes (§5.1)
// ============================================================================

TEST(ErrorCodesTest, PredefinedErrorCodesValues) {
  EXPECT_EQ(static_cast<int>(RpcErrorCode::ParseError), -32700);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::InvalidRequest), -32600);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::MethodNotFound), -32601);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::InvalidParams), -32602);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::InternalError), -32603);
}

TEST(ErrorCodesTest, ServerErrorRange) {
  EXPECT_EQ(static_cast<int>(RpcErrorCode::ServerErrorEnd), -32099);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::ServerErrorStart), -32000);
}

// ============================================================================
// JsonRpcException
// ============================================================================

TEST(ExceptionTest, ConstructWithEnumCode) {
  JsonRpcException ex(RpcErrorCode::ParseError, "Parse error");
  EXPECT_EQ(ex.code, -32700);
  EXPECT_STREQ(ex.what(), "Parse error");
  EXPECT_FALSE(ex.data.has_value());
}

TEST(ExceptionTest, ConstructWithIntCode) {
  JsonRpcException ex(-32000, "Server error");
  EXPECT_EQ(ex.code, -32000);
  EXPECT_STREQ(ex.what(), "Server error");
}

TEST(ExceptionTest, ConstructWithData) {
  JsonRpcException ex(RpcErrorCode::InvalidParams, "Bad params",
                      json({{"field", "name"}}));
  EXPECT_EQ(ex.code, -32602);
  ASSERT_TRUE(ex.data.has_value());
  EXPECT_EQ((*ex.data)["field"], "name");
}

// ============================================================================
// Edge cases
// ============================================================================

TEST(EdgeCaseTest, ExtraFieldsIgnored) {
  // JSON-RPC doesn't forbid extra fields; they should be silently ignored
  std::string raw = R"({
    "jsonrpc": "2.0",
    "method": "test",
    "id": 1,
    "extra_field": "should be ignored",
    "params": [1]
  })";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "test");
}

TEST(EdgeCaseTest, EmptyStringMethod) {
  // Spec doesn't forbid empty method name
  std::string raw = R"({"jsonrpc": "2.0", "method": "", "id": 1})";
  auto messages = JsonRpcParser::parse(raw);
  ASSERT_EQ(messages.size(), 1u);
  auto& msg = messages[0];
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "");
}

TEST(EdgeCaseTest, LargeIntegerId) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", INT64_MAX}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), INT64_MAX);
}

TEST(EdgeCaseTest, NegativeIntegerId) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", -42}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), -42);
}

TEST(EdgeCaseTest, ZeroId) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", 0}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 0);
}

TEST(EdgeCaseTest, EmptyParams_Array) {
  json j = {{"jsonrpc", "2.0"},
            {"method", "test"},
            {"id", 1},
            {"params", json::array()}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_array());
  EXPECT_EQ(req.params->size(), 0u);
}

TEST(EdgeCaseTest, EmptyParams_Object) {
  json j = {{"jsonrpc", "2.0"},
            {"method", "test"},
            {"id", 1},
            {"params", json::object()}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_object());
  EXPECT_EQ(req.params->size(), 0u);
}

// ============================================================================
// Disambiguation tests (parser routing)
// ============================================================================

TEST(DisambiguationTest, ResultField_RoutesToResponse) {
  auto messages =
      JsonRpcParser::parse(R"({"jsonrpc": "2.0", "result": 42, "id": 1})");
  ASSERT_EQ(messages.size(), 1u);
  EXPECT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
}

TEST(DisambiguationTest, ErrorField_RoutesToResponse) {
  auto messages = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -1, "message": "err"}, "id": 1})");
  ASSERT_EQ(messages.size(), 1u);
  EXPECT_TRUE(std::holds_alternative<JsonResponse>(messages[0]));
  auto resp = std::get<JsonResponse>(messages[0]);
  EXPECT_TRUE(resp.isError());
}

TEST(DisambiguationTest, MethodWithId_RoutesToRequest) {
  auto messages =
      JsonRpcParser::parse(R"({"jsonrpc": "2.0", "method": "test", "id": 1})");
  ASSERT_EQ(messages.size(), 1u);
  EXPECT_TRUE(std::holds_alternative<JsonRequest>(messages[0]));
}

TEST(DisambiguationTest, MethodWithoutId_RoutesToNotification) {
  auto messages = JsonRpcParser::parse(R"({"jsonrpc": "2.0", "method": "test"})");
  ASSERT_EQ(messages.size(), 1u);
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(messages[0]));
}