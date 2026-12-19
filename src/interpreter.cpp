#include "interpreter.hpp"
#include <cmath>

namespace nova {

RuntimeError::RuntimeError(Position position, const std::string& message)
    : std::runtime_error("Runtime error at " + std::to_string(position.line) + ":" +
                         std::to_string(position.column) + ": " + message),
      position(position) {}

namespace {
using T = TokenType;

bool boolean(const Value& value, const Token& op) {
    if (const auto* flag = std::get_if<bool>(&value)) return *flag;
    throw RuntimeError(op.start, "Expected boolean operand for '" + op.lexeme + "'.");
}

double number(const Value& value, const Token& op) {
    if (const auto* n = std::get_if<double>(&value)) return *n;
    throw RuntimeError(op.start, "Expected numeric operand for '" + op.lexeme + "'.");
}

Value numericBinary(double a, const Token& op, double b) {
    double result;
    switch (op.type) {
        case T::Less: return a < b;
        case T::LessEqual: return a <= b;
        case T::Greater: return a > b;
        case T::GreaterEqual: return a >= b;
        case T::Plus: result = a + b; break;
        case T::Minus: result = a - b; break;
        case T::Star: result = a * b; break;
        case T::Slash:
            if (b == 0) throw RuntimeError(op.start, "Division by zero.");
            result = a / b;
            break;
        case T::Percent:
            if (b == 0) throw RuntimeError(op.start, "Modulo by zero.");
            result = std::fmod(a, b);
            break;
        default: throw RuntimeError(op.start, "Unknown binary operator.");
    }
    if (!std::isfinite(result)) throw RuntimeError(op.start, "Numeric overflow.");
    return result;
}

Value binary(const Binary& expr) {
    const auto& op = expr.op;
    const Value left = evaluate(*expr.left);

    // Let C++ short-circuit the recursive call as well as the boolean operation.
    if (op.type == T::And) return boolean(left, op) && boolean(evaluate(*expr.right), op);
    if (op.type == T::Or) return boolean(left, op) || boolean(evaluate(*expr.right), op);

    const Value right = evaluate(*expr.right);
    if (op.type == T::EqualEqual) return left == right;
    if (op.type == T::BangEqual) return left != right;
    if (op.type == T::Plus) {
        const auto* a = std::get_if<std::string>(&left);
        const auto* b = std::get_if<std::string>(&right);
        if (a && b) return *a + *b;
        if (a || b) throw RuntimeError(op.start, "Expected two numbers or two strings for '+'.");
    }
    return numericBinary(number(left, op), op, number(right, op));
}
} // namespace

Value evaluate(const Expr& expression) {
    const auto& node = expression.node;
    if (const auto* literal = std::get_if<Literal>(&node)) return literal->value;
    if (const auto* group = std::get_if<Grouping>(&node)) return evaluate(*group->expression);
    if (const auto* unary = std::get_if<Unary>(&node)) {
        const Value operand = evaluate(*unary->operand);
        switch (unary->op.type) {
            case T::Minus: return -number(operand, unary->op);
            case T::Bang: return !boolean(operand, unary->op);
            default: throw RuntimeError(unary->op.start, "Unknown unary operator.");
        }
    }
    if (const auto* expr = std::get_if<Binary>(&node)) return binary(*expr);
    if (const auto* variable = std::get_if<Variable>(&node)) {
        throw RuntimeError(variable->name.start, "Variable lookup is not supported yet.");
    }
    throw RuntimeError(std::get<Assignment>(node).name.start, "Assignment is not supported yet.");
}

} // namespace nova
