#include "cppagents/lab00/hello.hpp"

namespace cppagents::lab00 {

std::string greet(std::string_view name) {
    std::string out;
    out.reserve(8 + name.size() + 1);
    out.append("Hello, ");
    out.append(name);
    out.append("!");
    return out;
}

}  // namespace cppagents::lab00