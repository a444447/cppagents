#pragma once

namespace cppagents::lab01 {

// The "overload pattern": bundle several lambdas into a single callable so
// std::visit can dispatch on a variant's active alternative.
//
// This helper is provided complete — you do not need to modify it.
// See README.md "C++ 新特性提示 #2" for an explanation of how it works.
template <class... Ts>
struct overload : Ts... {
    using Ts::operator()...;
};

// Deduction guide (C++17): lets `overload{lambda1, lambda2, ...}` work
// without spelling out the template arguments.
template <class... Ts>
overload(Ts...) -> overload<Ts...>;

}  // namespace cppagents::lab01
