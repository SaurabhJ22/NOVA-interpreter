#pragma once

#include <string>
#include <variant>

namespace nova {

// The first alternative makes a default-constructed value Nova's null.
using Value = std::variant<std::monostate, double, std::string, bool>;

std::string formatValue(const Value& value);

} // namespace nova
