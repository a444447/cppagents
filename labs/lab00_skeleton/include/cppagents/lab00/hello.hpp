#pragma once

#include <string>
#include <string_view>

namespace cppagents::lab00 {

// Returns "Hello, <name>!".
// Lab 0 sanity function — the simplest possible thing the test suite can verify.
std::string greet(std::string_view name);

}  // namespace cppagents::lab00