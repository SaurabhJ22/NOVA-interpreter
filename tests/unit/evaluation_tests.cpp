#include "interpreter.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include <iostream>

namespace {
using namespace nova;

Value run(std::string_view source) {
    return evaluate(parseExpression(tokenize(source)));
}

void expect(std::string_view source, const Value& expected) {
    const auto actual = run(source);
    if (actual != expected) {
        throw std::runtime_error(std::string(source) + " expected " + formatValue(expected) +
                                 ", got " + formatValue(actual));
    }
}

void reject(std::string_view source, std::string_view reason, std::size_t column,
            std::size_t line = 1) {
    try {
        run(source);
    } catch (const RuntimeError& error) {
        if (error.position.line == line && error.position.column == column &&
            std::string_view(error.what()).find(reason) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected runtime error for " + std::string(source));
}

void test(std::string_view name) {
    if (name == "arithmetic") {
        expect("10 + 20 * 3", 70.0);
        expect("-(10 + 20) * 3", -90.0);
        expect("8 - 3 - 2", 3.0);
        expect("7 / 2", 3.5);
    } else if (name == "remainder") {
        expect("7 % 3", 1.0);
        expect("-5.5 % 2", -1.5);
        expect("5 % -2", 1.0);
    } else if (name == "ordering") {
        expect("2 < 3", true);
        expect("2 <= 2", true);
        expect("3 > 4", false);
        expect("3 >= 4", false);
    } else if (name == "equality") {
        expect("null == null", true);
        expect("null != false", true);
        expect("1 == true", false);
        expect("false == false", true);
        expect("2 + 3 == 5", true);
        expect(R"("1" != 1)", true);
        expect(R"("ab" == "a" + "b")", true);
    } else if (name == "strings") {
        expect(R"("Hello, " + "Nova!\n")", std::string("Hello, Nova!\n"));
    } else if (name == "logic") {
        expect("!false && false || true", true);
        expect("true && false", false);
        expect("false || 2 < 1", false);
    } else if (name == "short_circuit") {
        expect("false && (1/0 == 0)", false);
        expect("true || (1%0 == 0)", true);
        reject("true && (1/0 == 0)", "Division", 11);
        reject("false || (1%0 == 0)", "Modulo", 12);
    } else if (name == "type_errors") {
        reject(R"("a" + 1)", "two strings", 5);
        reject(R"("a" < "b")", "numeric", 5);
        reject("true * 2", "numeric", 6);
        reject("-null", "numeric", 1);
        reject("!0", "boolean", 1);
        reject("1 || true", "boolean", 3);
        reject("true && 1", "boolean", 6);
    } else if (name == "zero") {
        reject("1 / (2-2)", "Division by zero", 3);
        reject("0 % -0", "Modulo by zero", 3);
    } else if (name == "overflow") {
        reject(std::string(308, '9') + "*10", "overflow", 309);
    } else if (name == "positions") {
        reject("1 +\n  2 / 0", "Division", 5, 2);
        reject("(1/0) + (2%0)", "Division", 3);
        reject("x", "Undefined variable", 1);
        reject("x = 1", "Undefined variable", 1);
    } else {
        throw std::runtime_error("Unknown test");
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        test(argv[1]);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
