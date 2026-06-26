#include "cppagents/chat_json.hpp"

#include "cppagents/message_json.hpp"  // brings Message to_json/from_json into scope
#include "cppagents/tool_json.hpp"     // brings ToolSchema to_json/from_json into scope
namespace cppagents {

void to_json(nlohmann::json& j, const ChatRequest& r) {
    // TODO(lab02): 序列化为 OpenAI 的请求体：
    //   {"model": r.model, "messages": r.messages}
    //   - temperature / max_tokens 只在 has_value() 时写出。
    //   提示：vector<Message> 可以直接赋给 json，会触发 Message 的 to_json。
    j["model"] = r.model;
    j["messages"] = r.messages;
    if (r.temperature.has_value()) {
        j["temperature"] = *r.temperature;
    }
    if (r.max_tokens.has_value()) {
        j["max_tokens"] = *r.max_tokens;
    }
    if (r.tools.has_value()) {
        j["tools"] = *r.tools;
    }
    
}

void from_json(const nlohmann::json& j, ChatRequest& r) {
    // TODO(lab02): 与 to_json 对称地还原 ChatRequest。
    //   - model / messages 必有，用 .at() 读。
    //   - temperature / max_tokens 用 j.contains(...) 判断后再读。
    r.model = j.at("model").get_to(r.model);
    r.messages = j.at("messages").get_to(r.messages);
    if (j.contains("temperature")) {
        r.temperature = j.at("temperature").get<double>();
    }
    if (j.contains("max_tokens")) {
        r.max_tokens = j.at("max_tokens").get<int>();
    }
    if (j.contains("tools")) {
        r.tools = j.at("tools").get<std::vector<ToolSchema>>();
    }
}

void to_json(nlohmann::json& j, const Usage& u) {
    // TODO(lab02): {"prompt_tokens":..., "completion_tokens":..., "total_tokens":...}
    j["prompt_tokens"] = u.prompt_tokens;
    j["completion_tokens"] = u.completion_tokens;
    j["total_tokens"] = u.total_tokens;
}

void from_json(const nlohmann::json& j, Usage& u) {
    // TODO(lab02): 反向，用 .at(...).get_to(...) 写得简洁些。
    u.prompt_tokens = j.at("prompt_tokens").get_to(u.prompt_tokens);
    u.completion_tokens = j.at("completion_tokens").get_to(u.completion_tokens);
    u.total_tokens = j.at("total_tokens").get_to(u.total_tokens);
}

void to_json(nlohmann::json& j, const Choice& c) {
    // TODO(lab02): {"index":..., "message":..., "finish_reason":...}
    //   message 字段会触发 Message 的 to_json。
    j["index"] = c.index;
    j["message"] = c.message;
    j["finish_reason"] = c.finish_reason;
}

void from_json(const nlohmann::json& j, Choice& c) {
    // TODO(lab02): 反向。
    c.index = j.at("index").get_to(c.index);
    c.message = j.at("message").get_to(c.message);
    c.finish_reason = j.at("finish_reason").get_to(c.finish_reason);
}
void to_json(nlohmann::json& j, const ChatResponse& r) {
    // TODO(lab02): {"id":..., "model":..., "choices":[...], "usage":{...}}
    j["id"] = r.id;
    j["model"] = r.model;
    j["choices"] = r.choices;  // vector<Choice> 会触发 Choice 的 to_json
    j["usage"] = r.usage;      // Usage 的 to
}

void from_json(const nlohmann::json& j, ChatResponse& r) {
    // TODO(lab02): 反向。
    //   注意：DeepSeek 响应里有 "object" / "created" 字段，我们故意不读 ——
    //   from_json 直接忽略未知字段是合法的（也有测试锁这个行为）。
    r.id = j.at("id").get_to(r.id);
    r.model = j.at("model").get_to(r.model);
    r.choices = j.at("choices").get_to(r.choices);
    r.usage = j.at("usage").get_to(r.usage);
}

}  // namespace cppagents
