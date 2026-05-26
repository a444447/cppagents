#pragma once

namespace cppagents {

// The "overload pattern": bundle several lambdas into a single callable so
// std::visit can dispatch on a variant's active alternative.
template <class... Ts>
struct overload : Ts... {
    using Ts::operator()...;
};

// Deduction guide (C++17): lets `overload{lambda1, lambda2, ...}` work
// without spelling out the template arguments.
template <class... Ts>
overload(Ts...) -> overload<Ts...>;

}  // namespace cppagents
