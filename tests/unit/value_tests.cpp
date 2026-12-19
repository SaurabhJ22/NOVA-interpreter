#include "value.hpp"

#include <charconv>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {

void expect(const nova::Value& value, std::string_view expected) {
    const auto actual = nova::formatValue(value);
    if (actual != expected) {
        throw std::runtime_error("Expected [" + std::string(expected) + "], got [" + actual + "]");
    }
}

void checkPrecision(double number) {
    const auto text = nova::formatValue(number);
    double restored = 0;
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, restored);
    if (result.ec != std::errc{} || result.ptr != end || restored != number) {
        throw std::runtime_error("Precision lost formatting " + text);
    }
}

} // namespace

int main() {
    try {
        expect(nova::Value{}, "null");
        expect(true, "true");
        expect(false, "false");
        expect(std::string{}, "");
        expect(std::string{"Nova\n\"test\""}, "Nova\n\"test\"");
        expect(0.0, "0");
        expect(-0.0, "0");
        expect(42.0, "42");
        expect(-3.25, "-3.25");
        expect(0.1, "0.1");
        checkPrecision(1.2345678901234567);
        checkPrecision(std::numeric_limits<double>::max());
        checkPrecision(std::numeric_limits<double>::denorm_min());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
