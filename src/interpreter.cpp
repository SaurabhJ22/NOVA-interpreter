#include "interpreter.hpp"
#include <cmath>
#include <iostream>
#include <unordered_set>

namespace nova {

RuntimeError::RuntimeError(Position position, const std::string& message)
    : std::runtime_error("Runtime error at " + std::to_string(position.line) + ":" +
                         std::to_string(position.column) + ": " + message),
      position(position) {}

namespace {
using T = TokenType;
struct ReturnValue { Value value; };
Value invoke(const Call& call, Environment& scope);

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

struct Element {
    ArrayPtr array;
    std::size_t offset;
};

Element locate(const Index& target, Environment& scope) {
    const auto object = evaluate(*target.object, scope);
    const auto* array = std::get_if<ArrayPtr>(&object);
    const auto position = target.bracket.start;
    if (!array) throw RuntimeError(position, "Only arrays can be indexed.");

    const auto index = evaluate(*target.index, scope);
    const auto* n = std::get_if<double>(&index);
    if (!n || !std::isfinite(*n) || *n < 0 || std::trunc(*n) != *n) {
        throw RuntimeError(position, "Array index must be a non-negative integer.");
    }
    if (*n >= (*array)->elements.size()) {
        throw RuntimeError(position, "Array index out of bounds.");
    }
    return {*array, static_cast<std::size_t>(*n)};
}

// A new edge into an array must not make it reachable from itself.
bool createsCycle(const ArrayPtr& destination, const Value& value) {
    const auto* root = std::get_if<ArrayPtr>(&value);
    if (!root) return false;
    std::vector<const Array*> pending{root->get()};
    std::unordered_set<const Array*> seen;
    while (!pending.empty()) {
        const auto* current = pending.back();
        pending.pop_back();
        if (current == destination.get()) return true;
        if (!seen.insert(current).second) continue;
        for (const auto& element : current->elements) {
            if (const auto* child = std::get_if<ArrayPtr>(&element)) pending.push_back(child->get());
        }
    }
    return false;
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
    if (const auto* literal = std::get_if<ArrayLiteral>(&node)) {
        auto array = std::make_shared<Array>();
        array->elements.reserve(literal->elements.size());
        for (const auto& element : literal->elements) {
            array->elements.push_back(evaluate(*element, scope));
        }
        return array;
    }
    if (const auto* index = std::get_if<Index>(&node)) {
        const auto target = locate(*index, scope);
        return target.array->elements[target.offset];
    }
    if (const auto* write = std::get_if<IndexedAssignment>(&node)) {
        const auto target = locate(write->target, scope);
        Value value = evaluate(*write->value, scope);
        if (createsCycle(target.array, value)) {
            throw RuntimeError(write->target.bracket.start, "Cyclic array reference.");
        }
        target.array->elements[target.offset] = value;
        return value;
    }
    if (const auto* call = std::get_if<Call>(&node)) return invoke(*call, scope);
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
    if (const auto* function = std::get_if<std::shared_ptr<const FunctionStmt>>(&statement)) {
        scope.defineFunction(*function);
    } else if (const auto* result = std::get_if<ReturnStmt>(&statement)) {
        throw ReturnValue{result->value ? evaluate(*result->value, scope) : Value{}};
    } else if (const auto* declaration = std::get_if<LetStmt>(&statement)) {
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
struct CallGuard {
    unsigned& depth;
    explicit CallGuard(unsigned& depth) : depth(depth) { ++depth; }
    ~CallGuard() { --depth; }
};

Value invoke(const Call& call, Environment& scope) {
    const auto callee = evaluate(*call.callee, scope);
    const auto* function = std::get_if<FunctionPtr>(&callee);
    const auto position = call.paren.start;
    if (!function) throw RuntimeError(position, "Value is not callable.");

    const auto& declaration = *(*function)->declaration;
    const auto count = declaration.parameters.size();
    if (call.arguments.size() != count) {
        throw RuntimeError(position, "Expected " + std::to_string(count) +
                           " arguments, got " + std::to_string(call.arguments.size()) + ".");
    }
    auto& global = scope.globals();
    if (global.callDepth >= 64) throw RuntimeError(position, "Call depth limit exceeded.");
    CallGuard guard(global.callDepth);
    Environment frame(global, (*function)->captures);
    for (std::size_t i = 0; i < count; ++i) {
        frame.define(declaration.parameters[i], evaluate(*call.arguments[i], scope));
    }
    try {
        executeSequence(declaration.body, frame, global.output ? *global.output : std::cout);
    } catch (RuntimeError& error) {
        if (!error.source) error.source = declaration.source;
        throw;
    } catch (const ReturnValue& result) {
        return result.value;
    }
    return {};
}
} // namespace

void execute(const Program& program, Environment& scope, std::ostream& output) {
    auto& global = scope.globals();
    struct OutputGuard {
        Environment& global;
        std::ostream* previous;
        ~OutputGuard() { global.output = previous; }
    } guard{global, global.output};
    global.output = &output;
    executeSequence(program, scope, output);
}

} // namespace nova
