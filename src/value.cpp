#include "value.hpp"

#include <charconv>
#include <stdexcept>

namespace nova {

std::string formatValue(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) {
        return "null";
    }
    if (const auto* text = std::get_if<std::string>(&value)) {
        return *text;
    }
    if (const auto* flag = std::get_if<bool>(&value)) {
        return *flag ? "true" : "false";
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

} // namespace nova
