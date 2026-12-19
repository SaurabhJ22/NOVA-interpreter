#pragma once

#include "token.hpp"
#include <stdexcept>
#include <string_view>
#include <vector>

namespace nova {

class LexError : public std::runtime_error {
public:
    LexError(Position position, const std::string& message);
    Position position;
};

// Returns a complete token stream ending in End or throws the first LexError.
std::vector<Token> tokenize(std::string_view source);

} // namespace nova
