#include "interpreter.hpp"
#include <cmath>
#include <ostream>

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

Value binary(const Binary& expr, Environment& scope) {
    const auto& op = expr.op;
    const Value left = evaluate(*expr.left, scope);

    // Let C++ short-circuit the recursive call as well as the boolean operation.
    if (op.type == T::And) return boolean(left, op) && boolean(evaluate(*expr.right, scope), op);
    if (op.type == T::Or) return boolean(left, op) || boolean(evaluate(*expr.right, scope), op);

    const Value right = evaluate(*expr.right, scope);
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
    Environment scope;
    return evaluate(expression, scope);
}

Value evaluate(const Expr& expression, Environment& scope) {
    const auto& node = expression.node;
    if (const auto* literal = std::get_if<Literal>(&node)) return literal->value;
    if (const auto* group = std::get_if<Grouping>(&node)) return evaluate(*group->expression, scope);
    if (const auto* unary = std::get_if<Unary>(&node)) {
        const Value operand = evaluate(*unary->operand, scope);
        switch (unary->op.type) {
            case T::Minus: return -number(operand, unary->op);
            case T::Bang: return !boolean(operand, unary->op);
            default: throw RuntimeError(unary->op.start, "Unknown unary operator.");
        }
    }
    if (const auto* expr = std::get_if<Binary>(&node)) return binary(*expr, scope);
    if (const auto* variable = std::get_if<Variable>(&node)) {
        return scope.lookup(variable->name);
    }
    const auto& assignment = std::get<Assignment>(node);
    auto& target = scope.lookup(assignment.name);
    target = evaluate(*assignment.value, scope);
    return target;
}

namespace {
bool conditionHolds(const Expr& condition, const Token& keyword, Environment& scope) {
    const Value value = evaluate(condition, scope);
    if (const auto* result = std::get_if<bool>(&value)) return *result;
    throw RuntimeError(keyword.start, "Expected boolean condition for '" + keyword.lexeme + "'.");
}

enum class Flow { Normal, Break, Continue };

Flow executeSequence(const Program& program, Environment& scope, std::ostream& output);

Flow executeStatement(const Stmt& statement, Environment& scope, std::ostream& output) {
    if (const auto* declaration = std::get_if<LetStmt>(&statement)) {
        const auto& name = declaration->name;
        // Reject duplicates before an initializer can change other bindings.
        if (scope.containsLocal(name)) {
            throw RuntimeError(name.start, "Duplicate declaration of '" + name.lexeme + "'.");
        }
        scope.define(name, evaluate(declaration->initializer, scope));
    } else if (const auto* print = std::get_if<PrintStmt>(&statement)) {
        output << formatValue(evaluate(print->expression, scope)) << '\n';
    } else if (const auto* expr = std::get_if<ExpressionStmt>(&statement)) {
        evaluate(expr->expression, scope);
    } else if (const auto* block = std::get_if<std::unique_ptr<Block>>(&statement)) {
        Environment local(&scope);
        return executeSequence((*block)->statements, local, output);
    } else if (const auto* branch = std::get_if<std::unique_ptr<IfStmt>>(&statement)) {
        const auto& choice = **branch;
        if (conditionHolds(choice.condition, choice.keyword, scope)) {
            return executeStatement(choice.thenBranch, scope, output);
        } else if (choice.elseBranch) {
            return executeStatement(*choice.elseBranch, scope, output);
        }
    } else if (std::holds_alternative<BreakStmt>(statement)) {
        return Flow::Break;
    } else if (std::holds_alternative<ContinueStmt>(statement)) {
        return Flow::Continue;
    } else if (const auto* node = std::get_if<std::unique_ptr<WhileStmt>>(&statement)) {
        const auto& loop = **node;
        while (conditionHolds(loop.condition, loop.keyword, scope)) {
            if (executeStatement(loop.body, scope, output) == Flow::Break) break;
        }
    } else {
        const auto& loop = *std::get<std::unique_ptr<ForStmt>>(statement);
        Environment local(&scope);
        if (loop.initializer) executeStatement(*loop.initializer, local, output);
        while (!loop.condition || conditionHolds(*loop.condition, loop.keyword, local)) {
            if (executeStatement(loop.body, local, output) == Flow::Break) break;
            // Both normal completion and continue advance the loop counter.
            if (loop.increment) evaluate(*loop.increment, local);
        }
    }
    return Flow::Normal;
}

Flow executeSequence(const Program& program, Environment& scope, std::ostream& output) {
    for (const auto& statement : program) {
        const Flow flow = executeStatement(statement, scope, output);
        if (flow != Flow::Normal) return flow;
    }
    return Flow::Normal;
}
} // namespace

void execute(const Program& program, Environment& scope, std::ostream& output) {
    executeSequence(program, scope, output);
}

} // namespace nova
