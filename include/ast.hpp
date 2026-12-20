#pragma once

#include "token.hpp"
#include "value.hpp"

#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nova {

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Literal {
    Value value;
    Position start;
};

struct Grouping {
    Position openingParen;
    ExprPtr expression;
};

struct Unary {
    Token op;
    ExprPtr operand;
};

struct Binary {
    ExprPtr left;
    Token op;
    ExprPtr right;
};

struct Variable {
    Token name;
};

struct Assignment {
    Token name;
    ExprPtr value;
};

struct ArrayLiteral {
    std::vector<ExprPtr> elements;
};

struct Index {
    ExprPtr object;
    Token bracket;
    ExprPtr index;
};

struct IndexedAssignment {
    Index target;
    ExprPtr value;
};

struct Call {
    ExprPtr callee;
    Token paren;
    std::vector<ExprPtr> arguments;
};

struct Expr {
    using Node = std::variant<Literal, Grouping, Unary, Binary, Variable, Assignment,
                              ArrayLiteral, Index, IndexedAssignment, Call>;
    Node node;

    explicit Expr(Node node) : node(std::move(node)) {}
};

// A statement owns its expression root directly. Only recursive edges need pointers.
struct ExpressionStmt {
    Expr expression;
};

struct PrintStmt {
    Position keyword;
    Expr expression;
};

struct LetStmt {
    Token name;
    Expr initializer;
};

struct Block;
struct IfStmt;
struct WhileStmt;
struct ForStmt;
struct FunctionStmt;
struct ReturnStmt {
    ExprPtr value;
};
struct BreakStmt {};
struct ContinueStmt {};
using Stmt = std::variant<ExpressionStmt, PrintStmt, LetStmt, std::unique_ptr<Block>,
                          std::unique_ptr<IfStmt>, std::unique_ptr<WhileStmt>,
                          std::unique_ptr<ForStmt>, BreakStmt, ContinueStmt,
                          std::shared_ptr<const FunctionStmt>, ReturnStmt>;
using Program = std::vector<Stmt>;

struct FunctionStmt {
    Token name;
    std::vector<Token> parameters;
    Program body;
    std::shared_ptr<const std::string> source;
};

struct Block {
    Program statements;
};

struct IfStmt {
    Token keyword;
    Expr condition;
    Stmt thenBranch;
    std::optional<Stmt> elseBranch;
};

struct WhileStmt {
    Token keyword;
    Expr condition;
    Stmt body;
};

struct ForStmt {
    Token keyword;
    std::optional<Stmt> initializer;
    ExprPtr condition;
    ExprPtr increment;
    Stmt body;
};

} // namespace nova
