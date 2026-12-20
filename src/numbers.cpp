#include "numbers.hpp"
#include <cmath>
#include <stdexcept>

#ifdef NOVA_FLOAT_CHARCONV
#include <charconv>
#else
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#endif

namespace nova {

NumberStatus parseNumber(std::string_view text, double& value, bool allowExponent) {
    if (text.empty() || text.front() == '+') return NumberStatus::Invalid;
#ifdef NOVA_FLOAT_CHARCONV
    const auto end = text.data() + text.size();
    const auto format = allowExponent ? std::chars_format::general : std::chars_format::fixed;
    const auto result = std::from_chars(text.data(), end, value, format);
    if (result.ec == std::errc::result_out_of_range) return NumberStatus::OutOfRange;
    if (result.ec != std::errc{} || result.ptr != end) return NumberStatus::Invalid;
#else
    // Some C++17 standard libraries only implement integer charconv.
    if (!allowExponent && text.find_first_of("eE") != text.npos) return NumberStatus::Invalid;
    std::istringstream stream{std::string(text)};
    stream.imbue(std::locale::classic());
    stream >> std::noskipws >> value;
    if (stream.fail()) return stream.eof() ? NumberStatus::OutOfRange : NumberStatus::Invalid;
    if (!stream.eof()) return NumberStatus::Invalid;
    const auto mantissa = text.substr(0, text.find_first_of("eE"));
    if (value == 0 && mantissa.find_first_of("123456789") != text.npos) {
        return NumberStatus::OutOfRange;
    }
#endif
    return std::isfinite(value) ? NumberStatus::Valid : NumberStatus::OutOfRange;
}

std::string formatNumber(double number) {
    if (number == 0) return "0";
#ifdef NOVA_FLOAT_CHARCONV
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), number,
                                      std::chars_format::general);
    if (result.ec == std::errc{}) return std::string(buffer, result.ptr);
#else
    // Use the fewest significant digits that preserve this double.
    for (int digits = 1; digits <= std::numeric_limits<double>::max_digits10; ++digits) {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(digits) << number;
        double restored = 0;
        if (parseNumber(out.str(), restored, true) == NumberStatus::Valid && restored == number) {
            if (digits < 6 && out.str().find('e') != std::string::npos &&
                std::abs(number) >= 1 && std::abs(number) < 1000000) {
                return std::to_string(static_cast<int>(number));
            }
            return out.str();
        }
    }
#endif
    throw std::runtime_error("Cannot format number.");
}

} // namespace nova
