#include "lexer.hpp"
#include <initializer_list>
#include <iostream>

namespace {
using T = nova::TokenType;

void check(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

void expectTypes(std::string_view input, std::initializer_list<T> expected) {
    const auto tokens = nova::tokenize(input);
    check(tokens.size() == expected.size() + 1, "Wrong token count");
    std::size_t i = 0;
    for (T type : expected) {
        check(tokens[i].type == type, "Wrong type for " + tokens[i].lexeme);
        ++i;
    }
    check(tokens.back().type == T::End && tokens.back().lexeme.empty(), "Missing End");
}

void expectError(std::string_view input, std::size_t line, std::size_t column,
                 std::string_view reason) {
    try {
        nova::tokenize(input);
    } catch (const nova::LexError& error) {
        check(error.position.line == line && error.position.column == column &&
              std::string_view(error.what()).find(reason) != std::string_view::npos,
              error.what());
        return;
    }
    throw std::runtime_error("Expected a lexical error");
}

void run(std::string_view name) {
    if (name == "empty") {
        expectTypes("", {});
        expectTypes(" \t\r\n// end", {});
    } else if (name == "words") {
        expectTypes("let print if else while for break continue fun return true false null "
                    "letter True _a2 input len",
                    {T::Let, T::Print, T::If, T::Else, T::While, T::For, T::Break,
                     T::Continue, T::Fun, T::Return, T::True, T::False, T::Null,
                     T::Identifier, T::Identifier, T::Identifier, T::Identifier, T::Identifier});
    } else if (name == "punctuation") {
        expectTypes("(){}[],;", {T::LeftParen, T::RightParen, T::LeftBrace, T::RightBrace,
                                T::LeftBracket, T::RightBracket, T::Comma, T::Semicolon});
    } else if (name == "operators") {
        expectTypes("+-*/% = == ! != < <= > >= && ||", {T::Plus, T::Minus, T::Star,
            T::Slash, T::Percent, T::Equal, T::EqualEqual, T::Bang, T::BangEqual,
            T::Less, T::LessEqual, T::Greater, T::GreaterEqual, T::And, T::Or});
    } else if (name == "numbers") {
        expectTypes("0 -42 10.25", {T::Number, T::Minus, T::Number, T::Number});
        check(nova::tokenize("10.25").at(0).lexeme == "10.25", "Decimal spelling");
        expectError("1.", 1, 2, "Unexpected");
    } else if (name == "strings") {
        const std::string raw = R"("//\n\t\"\\\r")";
        const auto tokens = nova::tokenize(raw);
        check(tokens.at(0).type == T::String && tokens[0].lexeme == raw &&
              tokens[0].stringValue == "//\n\t\"\\\r", "String decoding");
        expectTypes(R"("" "/*")", {T::String, T::String});
    } else if (name == "comments") {
        expectTypes("x/**//2/*a\nb*/;//tail", {T::Identifier, T::Slash, T::Number, T::Semicolon});
    } else if (name == "positions") {
        const auto tokens = nova::tokenize("//a\r\n\t/*b\nc*/ x\r==");
        check(tokens.at(0).start.line == 3 && tokens[0].start.column == 5, "x position");
        check(tokens.at(1).start.line == 4 && tokens[1].start.column == 1, "== position");
        check(tokens.at(2).start.line == 4 && tokens[2].start.column == 3, "End position");
    } else if (name == "declaration") {
        expectTypes("let x = 10 + 20;", {T::Let, T::Identifier, T::Equal, T::Number,
                                       T::Plus, T::Number, T::Semicolon});
        const auto tokens = nova::tokenize(std::string("let x"));
        check(tokens.at(1).lexeme == "x" && tokens[1].start.column == 5, "Name");
    } else if (name == "invalid_character") {
        expectError("\n\t@", 2, 2, "Unexpected character");
    } else if (name == "invalid_escape") {
        expectError(R"("ab\q")", 1, 4, "Invalid escape");
    } else if (name == "unfinished_string") {
        expectError(" \"abc", 1, 2, "Unterminated string");
        expectError("\"abc\\", 1, 1, "Unterminated string");
        expectError("\"a\nb\"", 1, 1, "Unterminated string");
    } else if (name == "unfinished_comment") {
        expectError("\n /*/", 2, 2, "Unterminated block comment");
    } else if (name == "incomplete_operator") {
        expectError("x &", 1, 3, "&&");
        expectError("|", 1, 1, "||");
    } else {
        throw std::runtime_error("Unknown test");
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        run(argv[1]);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
