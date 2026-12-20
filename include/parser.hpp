#pragma once

#include "ast.hpp"
#include <stdexcept>
#include <string_view>
#include <vector>

namespace nova {

class ParseError : public std::runtime_error {
public:
    ParseError(Position position, const std::string& message, bool incomplete = false);
    Position position;
    bool incomplete;
};

// Consume exactly one expression followed by the lexer's End token.
Expr parseExpression(const std::vector<Token>& tokens);
Program parseProgram(const std::vector<Token>& tokens, std::string_view source = {});

} // namespace nova
