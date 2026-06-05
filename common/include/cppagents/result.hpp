#pragma once

#include <optional>
#include <string>
#include <variant>

namespace cppagents {

// Lightweight error type used across the codebase. Categories are open-
// vocabulary strings ("network" / "http" / "parse" / "config") because
// downstream code only needs equality comparisons.
struct Error {
    std::string message;
    std::string category;
    std::optional<int> http_status;
    bool operator==(const Error&) const = default;
};

// Result<T> models the spec's std::variant<T, Error> error-handling style.
// Use the free helpers below for readable call sites:
//
//   Result<HttpResponse> r = client.send(req);
//   if (!is_ok(r)) { handle(get_error(r)); return; }
//   const auto& resp = get_value(r);
template <typename T>
using Result = std::variant<T, Error>;

template <typename T>
bool is_ok(const Result<T>& r) {
    return std::holds_alternative<T>(r);
}

template <typename T>
const T& get_value(const Result<T>& r) {
    return std::get<T>(r);
}

template <typename T>
T& get_value(Result<T>& r) {
    return std::get<T>(r);
}

template <typename T>
const Error& get_error(const Result<T>& r) {
    return std::get<Error>(r);
}

}  // namespace cppagents
