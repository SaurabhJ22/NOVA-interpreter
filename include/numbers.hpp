#pragma once

#include <string>
#include <string_view>

namespace nova {

enum class NumberStatus { Valid, Invalid, OutOfRange };

NumberStatus parseNumber(std::string_view text, double& value, bool allowExponent);
std::string formatNumber(double number);

} // namespace nova
