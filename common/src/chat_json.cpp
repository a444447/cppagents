#include "cppagents/chat_json.hpp"

#include "cppagents/message_json.hpp"  // brings Message to_json/from_json into scope

namespace cppagents {

void to_json(nlohmann::json& j, const ChatRequest& r) {
    // TODO(lab02): 序列化为 OpenAI 的请求体：
    //   {"model": r.model, "messages": r.messages}
    //   - temperature / max_tokens 只在 has_value() 时写出。
    //   提示：vector<Message> 可以直接赋给 json，会触发 Message 的 to_json。
    (void)j;
    (void)r;
}

void from_json(const nlohmann::json& j, ChatRequest& r) {
    // TODO(lab02): 与 to_json 对称地还原 ChatRequest。
    //   - model / messages 必有，用 .at() 读。
    //   - temperature / max_tokens 用 j.contains(...) 判断后再读。
    (void)j;
    (void)r;
}

void to_json(nlohmann::json& j, const Usage& u) {
    // TODO(lab02): {"prompt_tokens":..., "completion_tokens":..., "total_tokens":...}
    (void)j;
    (void)u;
}

void from_json(const nlohmann::json& j, Usage& u) {
    // TODO(lab02): 反向，用 .at(...).get_to(...) 写得简洁些。
    (void)j;
    (void)u;
}

void to_json(nlohmann::json& j, const Choice& c) {
    // TODO(lab02): {"index":..., "message":..., "finish_reason":...}
    //   message 字段会触发 Message 的 to_json。
    (void)j;
    (void)c;
}

void from_json(const nlohmann::json& j, Choice& c) {
    // TODO(lab02): 反向。
    (void)j;
    (void)c;
}

void to_json(nlohmann::json& j, const ChatResponse& r) {
    // TODO(lab02): {"id":..., "model":..., "choices":[...], "usage":{...}}
    (void)j;
    (void)r;
}

void from_json(const nlohmann::json& j, ChatResponse& r) {
    // TODO(lab02): 反向。
    //   注意：DeepSeek 响应里有 "object" / "created" 字段，我们故意不读 ——
    //   from_json 直接忽略未知字段是合法的（也有测试锁这个行为）。
    (void)j;
    (void)r;
}

}  // namespace cppagents
