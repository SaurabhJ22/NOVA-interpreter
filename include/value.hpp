#pragma once

#include <memory>
#include <vector>
#include <string>
#include <variant>

namespace nova {

struct Array;
using ArrayPtr = std::shared_ptr<Array>;

// The first alternative makes a default-constructed value Nova's null.
using Value = std::variant<std::monostate, double, std::string, bool, ArrayPtr>;

struct Array {
    std::vector<Value> elements;
};

std::string formatValue(const Value& value);

} // namespace nova
