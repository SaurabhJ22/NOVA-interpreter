#include "lexer.hpp"
#include "parser.hpp"
#include <iostream>

namespace {
using namespace nova;

std::string shape(const Expr& expr) {
    const auto& node = expr.node;
    if (auto* literal = std::get_if<Literal>(&node)) return formatValue(literal->value);
    if (auto* name = std::get_if<Variable>(&node)) return name->name.lexeme;
    if (auto* group = std::get_if<Grouping>(&node)) return "(group " + shape(*group->expression) + ")";
    if (auto* unary = std::get_if<Unary>(&node)) {
        return "(" + unary->op.lexeme + " " + shape(*unary->operand) + ")";
    }
    if (auto* assign = std::get_if<Assignment>(&node)) {
        return "(= " + assign->name.lexeme + " " + shape(*assign->value) + ")";
    }
    const auto& binary = std::get<Binary>(node);
    return "(" + binary.op.lexeme + " " + shape(*binary.left) + " " + shape(*binary.right) + ")";
}

void expect(std::string_view input, std::string_view expected) {
    const auto tree = parseExpression(tokenize(input));
    const auto actual = shape(tree);
    if (actual != expected) throw std::runtime_error("Unexpected tree: " + actual);
}

void reject(std::string_view input, std::size_t line, std::size_t column, std::string_view reason) {
    try {
        parseExpression(tokenize(input));
    } catch (const ParseError& error) {
        if (error.position.line == line && error.position.column == column &&
            std::string_view(error.what()).find(reason) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected syntax error");
}

void run(std::string_view test) {
    if (test == "arithmetic") {
        expect("10 + 20 * 3", "(+ 10 (* 20 3))");
        expect("8/4%3*2", "(* (% (/ 8 4) 3) 2)");
        expect("9-4-1", "(- (- 9 4) 1)");
    } else if (test == "grouping") {
        expect("(10+20)*3", "(* (group (+ 10 20)) 3)");
        expect("((2))", "(group (group 2))");
    } else if (test == "unary") {
        expect("!- -2*3", "(* (! (- (- 2))) 3)");
    } else if (test == "logical") {
        expect("true || false && !a == b", "(|| true (&& false (== (! a) b)))");
    } else if (test == "comparison") {
        expect("1+2<=3 != 4>5", "(!= (<= (+ 1 2) 3) (> 4 5))");
        expect("a<b == c>=d", "(== (< a b) (>= c d))");
    } else if (test == "assignment") {
        expect("a=b=c||d", "(= a (= b (|| c d)))");
    } else if (test == "literals") {
        expect("null", "null");
        expect("12.50", "12.5");
        const auto expr = parseExpression(tokenize(R"("a\nb")"));
        if (std::get<Literal>(expr.node).value != Value{std::string("a\nb")}) {
            throw std::runtime_error("String decoding");
        }
    } else if (test == "malformed") {
        reject("", 1, 1, "Expected expression");
        reject("1 +", 1, 4, "Expected expression");
        reject("()", 1, 2, "Expected expression");
        reject("(1+2", 1, 5, "Expected ')'");
        reject("2 3", 1, 3, "Unexpected token");
        reject("true;", 1, 5, "Unexpected token");
    } else if (test == "targets") {
        reject("1=2", 1, 2, "Invalid assignment");
        reject("a+b=3", 1, 4, "Invalid assignment");
        reject("(a)=1", 1, 4, "Invalid assignment");
    } else if (test == "positions") {
        reject("1 + // missing\r\n  * 2", 2, 3, "Expected expression");
        const auto expr = parseExpression(tokenize("1\n + 2"));
        const auto& op = std::get<Binary>(expr.node).op;
        if (op.start.line != 2 || op.start.column != 2) throw std::runtime_error("Operator location");
    } else if (test == "limits") {
        reject(std::string(400, '9'), 1, 1, "range");
        reject(std::string(256, '!') + "true", 1, 257, "nesting");
        std::string chain = "1";
        for (int i = 0; i < 1025; ++i) chain += "+1";
        reject(chain, 1, 2050, "Operator limit");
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
