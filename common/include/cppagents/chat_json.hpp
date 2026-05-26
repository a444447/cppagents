#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/chat.hpp"

namespace cppagents {

// ADL hooks for the chat envelope types. Implement in src/chat_json.cpp.

void to_json(nlohmann::json& j, const ChatRequest& r);
void from_json(const nlohmann::json& j, ChatRequest& r);

void to_json(nlohmann::json& j, const Usage& u);
void from_json(const nlohmann::json& j, Usage& u);

void to_json(nlohmann::json& j, const Choice& c);
void from_json(const nlohmann::json& j, Choice& c);

void to_json(nlohmann::json& j, const ChatResponse& r);
void from_json(const nlohmann::json& j, ChatResponse& r);

}  // namespace cppagents
