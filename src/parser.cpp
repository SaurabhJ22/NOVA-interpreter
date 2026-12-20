#include "parser.hpp"
#include <charconv>

namespace nova {

ParseError::ParseError(Position position, const std::string& message, bool incomplete)
    : std::runtime_error("Syntax error at " + std::to_string(position.line) + ":" +
                         std::to_string(position.column) + ": " + message),
      position(position), incomplete(incomplete) {}

namespace {
using T = TokenType;

int precedence(T type) {
    switch (type) {
        case T::Equal: return 1;
        case T::Or: return 2;
        case T::And: return 3;
        case T::EqualEqual: case T::BangEqual: return 4;
        case T::Less: case T::LessEqual: case T::Greater: case T::GreaterEqual: return 5;
        case T::Plus: case T::Minus: return 6;
        case T::Star: case T::Slash: case T::Percent: return 7;
        default: return 0;
    }
}

double number(const Token& token) {
    double value = 0;
    const char* begin = token.lexeme.data();
    const char* end = begin + token.lexeme.size();
    const auto result = std::from_chars(begin, end, value, std::chars_format::fixed);
    if (result.ec == std::errc::result_out_of_range) {
        throw ParseError(token.start, "Number outside supported range.");
    }
    if (result.ec != std::errc{} || result.ptr != end) {
        throw ParseError(token.start, "Invalid number.");
    }
    return value;
}

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens, std::string_view source = {})
        : tokens(tokens), source(source) {
        if (tokens.empty() || tokens.back().type != T::End) {
            throw ParseError(tokens.empty() ? Position{} : tokens.back().start,
                             "Missing end token.");
        }
    }

    Program program() {
        Program result;
        while (current < tokens.size() - 1) {
            result.push_back(statement(0, false));
        }
        return result;
    }

    Expr parse() {
        auto root = expression(1, 0);
        if (current != tokens.size() - 1) {
            throw ParseError(peek().start, "Unexpected token after expression.");
        }
        return std::move(*root);
    }

private:
    const std::vector<Token>& tokens;
    std::string_view source;
    std::shared_ptr<const std::string> functionSource;
    std::size_t current = 0;
    unsigned operators = 0;
    unsigned functionDepth = 0;

    const Token& peek() const { return tokens[current]; }
    const Token& consume(T type, const char* message) {
        if (peek().type != type) throw ParseError(peek().start, message, peek().type == T::End);
        return tokens[current++];
    }

    Stmt statement(unsigned depth, bool inLoop);
    Stmt body(unsigned depth, bool inLoop);
    Stmt declarationOrExpression();
    Stmt forLoop(unsigned depth);
    Stmt function(unsigned depth);
    ExprPtr expression(int minimum, unsigned depth);
    ExprPtr prefix(unsigned depth);
};

Stmt Parser::body(unsigned depth, bool inLoop) {
    if (peek().type == T::Let || peek().type == T::Fun) {
        throw ParseError(peek().start, "Enclose a declaration in a block.");
    }
    return statement(depth + 1, inLoop);
}

Stmt Parser::statement(unsigned depth, bool inLoop) {
    operators = 0;
    const auto type = peek().type;
    const bool nested = type == T::LeftBrace || type == T::If || type == T::While ||
                        type == T::For || type == T::Fun;
    if (depth >= 128 && nested) {
        throw ParseError(peek().start, "Statement nesting limit exceeded.");
    }
    if (type == T::Fun) return function(depth);
    if (type == T::Return) {
        const auto& keyword = tokens[current++];
        if (!functionDepth) throw ParseError(keyword.start, "Return outside a function.");
        ExprPtr result;
        if (peek().type != T::Semicolon) result = expression(1, 0);
        consume(T::Semicolon, "Expected ';' after return.");
        return ReturnStmt{std::move(result)};
    }
    if (type == T::For) return forLoop(depth);
    if (type == T::Break || type == T::Continue) {
        const Token& keyword = tokens[current++];
        if (!inLoop) {
            throw ParseError(keyword.start, "'" + keyword.lexeme + "' outside a loop.");
        }
        consume(T::Semicolon, "Expected ';' after loop control.");
        if (type == T::Break) return BreakStmt{};
        return ContinueStmt{};
    }
    if (type == T::If || type == T::While) {
        const Token& keyword = tokens[current++];
        consume(T::LeftParen, "Expected '(' before condition.");
        auto condition = expression(1, 0);
        consume(T::RightParen, "Expected ')' after condition.");
        auto branch = body(depth, inLoop || type == T::While);
        if (type == T::While) {
            return std::make_unique<WhileStmt>(WhileStmt{
                keyword, std::move(*condition), std::move(branch)});
        }
        std::optional<Stmt> alternative;
        if (peek().type == T::Else) {
            ++current;
            alternative = body(depth, inLoop);
        }
        return std::make_unique<IfStmt>(IfStmt{
            keyword, std::move(*condition), std::move(branch), std::move(alternative)});
    }
    if (type == T::LeftBrace) {
        ++current;
        auto block = std::make_unique<Block>();
        while (peek().type != T::RightBrace && peek().type != T::End) {
            block->statements.push_back(statement(depth + 1, inLoop));
        }
        consume(T::RightBrace, "Expected '}' after block.");
        return block;
    }

    if (peek().type == T::Print) {
        const Position keyword = tokens[current++].start;
        consume(T::LeftParen, "Expected '(' after print.");
        auto value = expression(1, 0);
        consume(T::RightParen, "Expected ')' after value.");
        consume(T::Semicolon, "Expected ';' after print.");
        return PrintStmt{keyword, std::move(*value)};
    }

    return declarationOrExpression();
}

Stmt Parser::function(unsigned depth) {
    ++current;
    const Token& name = consume(T::Identifier, "Expected function name.");
    consume(T::LeftParen, "Expected '(' after function name.");
    std::vector<Token> parameters;
    if (peek().type != T::RightParen) {
        while (true) {
            const auto& param = consume(T::Identifier, "Expected parameter name.");
            for (const auto& previous : parameters) {
                if (previous.lexeme == param.lexeme) {
                    throw ParseError(param.start, "Duplicate parameter '" + param.lexeme + "'.");
                }
            }
            parameters.push_back(param);
            if (peek().type != T::Comma) break;
            ++current;
        }
    }
    consume(T::RightParen, "Expected ')' after parameters.");
    consume(T::LeftBrace, "Expected '{' before function body.");
    ++functionDepth;
    Program statements;
    while (peek().type != T::RightBrace && peek().type != T::End) {
        // Loop control never crosses a function boundary.
        statements.push_back(statement(depth + 1, false));
    }
    --functionDepth;
    consume(T::RightBrace, "Expected '}' after function body.");
    // All functions in one submission share the original text for later diagnostics.
    if (!source.empty() && !functionSource) functionSource = std::make_shared<std::string>(source);
    return std::make_shared<const FunctionStmt>(
        FunctionStmt{name, std::move(parameters), std::move(statements), functionSource});
}

Stmt Parser::forLoop(unsigned depth) {
    const Token& keyword = tokens[current++];
    consume(T::LeftParen, "Expected '(' after for.");
    std::optional<Stmt> initializer;
    if (peek().type == T::Semicolon) {
        ++current;
    } else {
        initializer = declarationOrExpression();
    }

    operators = 0;
    ExprPtr condition;
    if (peek().type != T::Semicolon) condition = expression(1, 0);
    consume(T::Semicolon, "Expected ';' after loop condition.");

    operators = 0;
    ExprPtr increment;
    if (peek().type != T::RightParen) increment = expression(1, 0);
    consume(T::RightParen, "Expected ')' after for clauses.");
    return std::make_unique<ForStmt>(ForStmt{
        keyword, std::move(initializer), std::move(condition), std::move(increment),
        body(depth, true)});
}

Stmt Parser::declarationOrExpression() {
    if (peek().type == T::Let) {
        ++current;
        const Token& name = consume(T::Identifier, "Expected variable name.");
        consume(T::Equal, "Expected '=' after variable name.");
        auto initializer = expression(1, 0);
        consume(T::Semicolon, "Expected ';' after declaration.");
        return LetStmt{name, std::move(*initializer)};
    }
    auto value = expression(1, 0);
    consume(T::Semicolon, "Expected ';' after expression.");
    return ExpressionStmt{std::move(*value)};
}

ExprPtr Parser::expression(int minimum, unsigned depth) {
    if (depth >= 256) {
        throw ParseError(peek().start, "Expression nesting limit exceeded.");
    }
    auto left = prefix(depth);
    while (peek().type == T::LeftBracket || peek().type == T::LeftParen) {
        const Token& bracket = tokens[current++];
        if (++operators > 1024) throw ParseError(bracket.start, "Operator limit exceeded.");
        if (bracket.type == T::LeftParen) {
            std::vector<ExprPtr> arguments;
            if (peek().type != T::RightParen) {
                while (true) {
                    arguments.push_back(expression(1, depth + 1));
                    if (peek().type != T::Comma) break;
                    ++current;
                }
            }
            consume(T::RightParen, "Expected ')' after arguments.");
            left = std::make_unique<Expr>(Call{std::move(left), bracket, std::move(arguments)});
            continue;
        }
        auto index = expression(1, depth + 1);
        consume(T::RightBracket, "Expected ']' after index.");
        left = std::make_unique<Expr>(Index{std::move(left), bracket, std::move(index)});
    }
    while (precedence(peek().type) >= minimum) {
        const Token& op = tokens[current++];
        // A long left-associative chain also needs stack space during tree destruction.
        if (++operators > 1024) {
            throw ParseError(op.start, "Operator limit exceeded.");
        }
        const int level = precedence(op.type);
        if (op.type == T::Equal) {
            const auto* variable = std::get_if<Variable>(&left->node);
            auto* index = std::get_if<Index>(&left->node);
            if (!variable && !index) throw ParseError(op.start, "Invalid assignment target.");
            // Equal precedence on the right lets a = b = c assign b first.
            auto right = expression(level, depth + 1);
            if (variable) {
                left = std::make_unique<Expr>(Assignment{variable->name, std::move(right)});
            } else {
                left = std::make_unique<Expr>(IndexedAssignment{std::move(*index), std::move(right)});
            }
        } else {
            auto right = expression(level + 1, depth + 1);
            left = std::make_unique<Expr>(Binary{std::move(left), op, std::move(right)});
        }
    }
    return left;
}

ExprPtr Parser::prefix(unsigned depth) {
    const Token& token = tokens[current++];
    switch (token.type) {
        case T::Minus: case T::Bang:
            return std::make_unique<Expr>(Unary{token, expression(8, depth + 1)});
        case T::LeftParen: {
            auto inner = expression(1, depth + 1);
            if (peek().type != T::RightParen) {
                throw ParseError(peek().start, "Expected ')' after expression.", peek().type == T::End);
            }
            ++current;
            return std::make_unique<Expr>(Grouping{token.start, std::move(inner)});
        }
        case T::LeftBracket: {
            ArrayLiteral array;
            if (peek().type != T::RightBracket) {
                while (true) {
                    array.elements.push_back(expression(1, depth + 1));
                    if (peek().type != T::Comma) break;
                    ++current;
                }
            }
            consume(T::RightBracket, "Expected ']' after array elements.");
            return std::make_unique<Expr>(std::move(array));
        }
        case T::Identifier:
            return std::make_unique<Expr>(Variable{token});
        case T::Number:
            return std::make_unique<Expr>(Literal{number(token), token.start});
        case T::String:
            return std::make_unique<Expr>(Literal{token.stringValue, token.start});
        case T::True: case T::False:
            return std::make_unique<Expr>(Literal{token.type == T::True, token.start});
        case T::Null:
            return std::make_unique<Expr>(Literal{Value{}, token.start});
        default:
            if (token.type == T::End) {
                throw ParseError(token.start, "Expected expression at end of input.", true);
            }
            throw ParseError(token.start, "Expected expression before '" + token.lexeme + "'.");
    }
}
} // namespace

Expr parseExpression(const std::vector<Token>& tokens) {
    return Parser(tokens).parse();
}

Program parseProgram(const std::vector<Token>& tokens, std::string_view source) {
    return Parser(tokens, source).program();
}

} // namespace nova
