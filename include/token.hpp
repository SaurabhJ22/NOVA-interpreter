#pragma once

#include <cstddef>
#include <string>

namespace nova {

enum class TokenType {
    LeftParen, RightParen, LeftBrace, RightBrace, LeftBracket, RightBracket,
    Comma, Semicolon, Plus, Minus, Star, Slash, Percent,
    Equal, EqualEqual, Bang, BangEqual, Less, LessEqual, Greater, GreaterEqual,
    And, Or, Identifier, Number, String,
    Let, Print, If, Else, While, For, Break, Continue, Fun, Return,
    True, False, Null, End
};

struct Position {
    std::size_t line = 1;
    std::size_t column = 1;
};

struct Token {
    TokenType type;
    std::string lexeme;
    Position start;
    std::string stringValue; // Decoded contents for String tokens only.
};

} // namespace nova
