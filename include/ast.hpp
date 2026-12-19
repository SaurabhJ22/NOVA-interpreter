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

struct Expr {
    using Node = std::variant<Literal, Grouping, Unary, Binary, Variable, Assignment>;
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
using Stmt = std::variant<ExpressionStmt, PrintStmt, LetStmt, std::unique_ptr<Block>,
                          std::unique_ptr<IfStmt>, std::unique_ptr<WhileStmt>>;
using Program = std::vector<Stmt>;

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

} // namespace nova
