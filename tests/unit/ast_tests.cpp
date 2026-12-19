#include "ast.hpp"
#include "lexer.hpp"

#include <iostream>
#include <stdexcept>
#include <type_traits>

namespace {
using namespace nova;

static_assert(!std::is_copy_constructible_v<Expr>);
static_assert(std::is_move_constructible_v<Stmt>);

ExprPtr number(double value, Position start) {
    return std::make_unique<Expr>(Literal{value, start});
}

// Build by hand to exercise ownership independently of parsing.
Stmt makePrint() {
    const auto tokens = tokenize("print(10 + 20 * 3);");
    auto product = std::make_unique<Expr>(Binary{
        number(20.0, tokens.at(4).start), tokens.at(5), number(3.0, tokens.at(6).start)});
    Expr sum{Binary{number(10.0, tokens.at(2).start), tokens.at(3), std::move(product)}};
    return PrintStmt{tokens.at(0).start, std::move(sum)};
}

void checkPrint() {
    const Stmt statement = makePrint();
    const auto& print = std::get<PrintStmt>(statement);
    const auto& sum = std::get<Binary>(print.expression.node);
    const auto& product = std::get<Binary>(sum.right->node);
    if (print.keyword.column != 1 || sum.op.type != TokenType::Plus ||
        product.op.type != TokenType::Star || product.op.start.column != 15 ||
        std::get<Literal>(sum.left->node).value != Value{10.0} ||
        std::get<Literal>(product.left->node).value != Value{20.0} ||
        std::get<Literal>(product.right->node).value != Value{3.0}) {
        throw std::runtime_error("Incorrect print expression tree");
    }
}

void checkGrouping() {
    const auto tokens = tokenize("!(false);");
    auto literal = std::make_unique<Expr>(Literal{false, tokens.at(2).start});
    auto group = std::make_unique<Expr>(Grouping{tokens.at(1).start, std::move(literal)});
    Stmt original = ExpressionStmt{Expr{Unary{tokens.at(0), std::move(group)}}};
    const Stmt moved = std::move(original);
    const auto& root = std::get<ExpressionStmt>(moved).expression;
    const auto& unary = std::get<Unary>(root.node);
    const auto& grouping = std::get<Grouping>(unary.operand->node);
    const auto& inner = std::get<Literal>(grouping.expression->node);
    if (unary.op.type != TokenType::Bang || grouping.openingParen.column != 2 ||
        inner.start.column != 3 || inner.value != Value{false}) {
        throw std::runtime_error("Incorrect grouped expression after move");
    }
}
} // namespace

int main() {
    try {
        checkPrint();
        checkGrouping();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
