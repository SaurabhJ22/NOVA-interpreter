#include "value.hpp"
#include "function.hpp"

#include <unordered_set>
#include <charconv>
#include <stdexcept>

namespace nova {

// A new edge into an array must not make it reachable from itself.
bool createsCycle(const ArrayPtr& destination, const Value& value) {
    const auto* root = std::get_if<ArrayPtr>(&value);
    if (!root) return false;
    std::vector<const Array*> pending{root->get()};
    std::unordered_set<const Array*> seen;
    while (!pending.empty()) {
        const auto* current = pending.back();
        pending.pop_back();
        if (current == destination.get()) return true;
        if (!seen.insert(current).second) continue;
        for (const auto& element : current->elements) {
            if (const auto* child = std::get_if<ArrayPtr>(&element)) pending.push_back(child->get());
        }
    }
    return false;
}

static std::string formatScalar(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) {
        return "null";
    }
    if (const auto* text = std::get_if<std::string>(&value)) {
        return *text;
    }
    if (const auto* flag = std::get_if<bool>(&value)) {
        return *flag ? "true" : "false";
    }

    if (const auto* fn = std::get_if<FunctionPtr>(&value)) {
        if ((*fn)->builtin) return "<builtin " + (*fn)->builtin->name + ">";
        return "<fun " + (*fn)->declaration->name.lexeme + ">";
    }
    const double number = std::get<double>(value);
    if (number == 0) {
        return "0"; // Display both signs of zero consistently.
    }

    // General format keeps ordinary integers readable and preserves precision.
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), number,
                                      std::chars_format::general);
    if (result.ec != std::errc{}) {
        throw std::runtime_error("Cannot format number.");
    }
    return std::string(buffer, result.ptr);
}

namespace {
void appendValue(std::string& result, const Value& value, unsigned depth, unsigned& remaining) {
    const auto* array = std::get_if<ArrayPtr>(&value);
    if (!array) {
        result += formatScalar(value);
        return;
    }
    if (depth >= 256) {
        result += "[...]";
        return;
    }
    result += '[';
    bool first = true;
    for (const auto& element : (*array)->elements) {
        if (!first) result += ", ";
        first = false;
        if (remaining == 0) {
            result += "...";
            break;
        }
        --remaining;
        appendValue(result, element, depth + 1, remaining);
    }
    result += ']';
}
} // namespace

std::string formatValue(const Value& value) {
    // Repeated aliases can expand exponentially even when no cycles exist.
    unsigned remaining = 100000;
    std::string result;
    appendValue(result, value, 0, remaining);
    return result;
}

} // namespace nova
