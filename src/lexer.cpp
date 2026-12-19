#include "lexer.hpp"
#include <unordered_map>
#include <utility>

namespace nova {

LexError::LexError(Position position, const std::string& message, bool incomplete)
    : std::runtime_error("Lexical error at " + std::to_string(position.line) + ":" +
                         std::to_string(position.column) + ": " + message),
      position(position), incomplete(incomplete) {}

namespace {
using Type = TokenType;

bool digit(char c) {
    return c >= '0' && c <= '9';
}

bool identifierStart(char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

Type wordType(std::string_view word) {
    static const std::unordered_map<std::string_view, Type> keywords{
        {"let", Type::Let}, {"print", Type::Print}, {"if", Type::If},
        {"else", Type::Else}, {"while", Type::While}, {"for", Type::For},
        {"break", Type::Break}, {"continue", Type::Continue}, {"fun", Type::Fun},
        {"return", Type::Return}, {"true", Type::True}, {"false", Type::False},
        {"null", Type::Null}
    };
    const auto found = keywords.find(word);
    return found == keywords.end() ? Type::Identifier : found->second;
}

class Lexer {
public:
    explicit Lexer(std::string_view source) : source(source) {}

    std::vector<Token> scan() {
        while (current < source.size()) {
            start = current;
            tokenStart = position;
            scanOne();
        }
        tokens.push_back({Type::End, "", position, ""});
        return std::move(tokens);
    }

private:
    std::string_view source;
    std::vector<Token> tokens;
    std::size_t current = 0;
    std::size_t start = 0;
    Position position;
    Position tokenStart;

    char peek(std::size_t ahead = 0) const {
        return current + ahead < source.size() ? source[current + ahead] : '\0';
    }

    char advance() {
        const char c = source[current++];
        if (c == '\r' || c == '\n') {
            // Treat a Windows CRLF pair as one line ending.
            if (c == '\r' && peek() == '\n') {
                ++current;
            }
            ++position.line;
            position.column = 1;
            return '\n';
        }
        ++position.column;
        return c;
    }

    bool match(char expected) {
        if (peek() != expected) {
            return false;
        }
        advance();
        return true;
    }

    void emit(Type type, std::string value = {}) {
        tokens.push_back({type, std::string(source.substr(start, current - start)),
                          tokenStart, std::move(value)});
    }

    void scanOne();
    void scanSlash();
    void scanString();
};

void Lexer::scanOne() {
    const char c = advance();
    if (identifierStart(c)) {
        while (identifierStart(peek()) || digit(peek())) {
            advance();
        }
        return emit(wordType(source.substr(start, current - start)));
    }
    if (digit(c)) {
        while (digit(peek())) {
            advance();
        }
        if (peek() == '.' && digit(peek(1))) {
            advance();
            while (digit(peek())) {
                advance();
            }
        }
        return emit(Type::Number);
    }

    switch (c) {
        case ' ': case '\t': case '\n': case '\f': case '\v': return;
        case '(': return emit(Type::LeftParen);
        case ')': return emit(Type::RightParen);
        case '{': return emit(Type::LeftBrace);
        case '}': return emit(Type::RightBrace);
        case '[': return emit(Type::LeftBracket);
        case ']': return emit(Type::RightBracket);
        case ',': return emit(Type::Comma);
        case ';': return emit(Type::Semicolon);
        case '+': return emit(Type::Plus);
        case '-': return emit(Type::Minus);
        case '*': return emit(Type::Star);
        case '%': return emit(Type::Percent);
        case '/': return scanSlash();
        case '"': return scanString();
        case '=': return emit(match('=') ? Type::EqualEqual : Type::Equal);
        case '!': return emit(match('=') ? Type::BangEqual : Type::Bang);
        case '<': return emit(match('=') ? Type::LessEqual : Type::Less);
        case '>': return emit(match('=') ? Type::GreaterEqual : Type::Greater);
        case '&':
            if (match('&')) return emit(Type::And);
            throw LexError(tokenStart, "Expected '&&'.");
        case '|':
            if (match('|')) return emit(Type::Or);
            throw LexError(tokenStart, "Expected '||'.");
        default:
            if (c >= 32 && c <= 126) {
                throw LexError(tokenStart, std::string("Unexpected character '") + c + "'.");
            }
            throw LexError(tokenStart, "Unexpected character.");
    }
}

void Lexer::scanSlash() {
    if (match('/')) {
        while (current < source.size() && peek() != '\n' && peek() != '\r') {
            advance();
        }
    } else if (match('*')) {
        while (current < source.size()) {
            if (advance() == '*' && match('/')) return;
        }
        throw LexError(tokenStart, "Unterminated block comment.", true);
    } else {
        emit(Type::Slash);
    }
}

void Lexer::scanString() {
    std::string value;
    while (current < source.size()) {
        const Position here = position;
        const char c = advance();
        if (c == '"') return emit(Type::String, std::move(value));
        if (c == '\n') throw LexError(tokenStart, "Unterminated string.");
        if (c != '\\') {
            value += c;
            continue;
        }
        if (current == source.size()) break;
        switch (advance()) {
            case 'n': value += '\n'; break;
            case 't': value += '\t'; break;
            case 'r': value += '\r'; break;
            case '"': value += '"'; break;
            case '\\': value += '\\'; break;
            default: throw LexError(here, "Invalid escape sequence.");
        }
    }
    throw LexError(tokenStart, "Unterminated string.");
}

} // namespace

std::vector<Token> tokenize(std::string_view source) {
    return Lexer(source).scan();
}

} // namespace nova
