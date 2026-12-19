#include "interpreter.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include <iostream>
#include <sstream>

namespace {
using namespace nova;

void expect(Environment& scope, std::string_view source, std::string_view expected) {
    std::ostringstream output;
    execute(parseProgram(tokenize(source)), scope, output);
    if (output.str() != expected) {
        throw std::runtime_error("Unexpected output: " + output.str());
    }
}

template<class Error>
void reject(Environment& scope, std::string_view source, std::string_view reason,
            std::size_t column, std::size_t line = 1) {
    try {
        expect(scope, source, "");
    } catch (const Error& error) {
        if (error.position.line == line && error.position.column == column &&
            std::string_view(error.what()).find(reason) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected error for " + std::string(source));
}

void run(std::string_view test) {
    Environment scope;
    if (test == "printing") {
        expect(scope, "/* empty */ {}", "");
        expect(scope, R"(2+3; print("Nova"); print(null); print(2<3); print(1+2*3);)",
               "Nova\nnull\ntrue\n7\n");
    } else if (test == "reassignment") {
        expect(scope, "let a=0; let b=1; print(a=b=3); print(a+b);", "3\n6\n");
        expect(scope, R"(a="text"; print(a); a=false; true || (a=true); print(a);)", "text\nfalse\n");
    } else if (test == "shadowing") {
        expect(scope, "let x=10; {let x=20; {x=x+1;} print(x);} print(x);", "21\n10\n");
    } else if (test == "lifetime") {
        expect(scope, "{let y=1;} {let y=2; print(y);}", "2\n");
        reject<RuntimeError>(scope, "print(y);", "Undefined variable 'y'", 7);
    } else if (test == "parent_scope") {
        expect(scope, "let n=4; {{n=n*2;}} print(n);", "8\n");
    } else if (test == "undefined") {
        reject<RuntimeError>(scope, "\n  missing=2;", "Undefined variable 'missing'", 3, 2);
        reject<RuntimeError>(scope, "print(x); let x=2;", "Undefined variable", 7);
    } else if (test == "duplicate") {
        expect(scope, "let x=1;", "");
        reject<RuntimeError>(scope, "let x=(x=2);", "Duplicate declaration", 5);
        expect(scope, "print(x);", "1\n");
    } else if (test == "initializer") {
        reject<RuntimeError>(scope, "let n=n;", "Undefined variable", 7);
        expect(scope, "let n=1; {let n=n+1; print(n);} print(n);", "2\n1\n");
    } else if (test == "recovery") {
        expect(scope, "let x=1;", "");
        reject<RuntimeError>(scope, "{x=2; {let x=3; let y=4; 1/0;}}", "Division", 27);
        expect(scope, "print(x); let y=7; print(y);", "2\n7\n");
    } else if (test == "syntax") {
        reject<ParseError>(scope, "let =1;", "variable name", 5);
        reject<ParseError>(scope, "let x;", "Expected '='", 6);
        reject<ParseError>(scope, "print 1;", "Expected '('", 7);
        reject<ParseError>(scope, "print(1;", "Expected ')'", 8);
        reject<ParseError>(scope, "let x=1; {", "Expected '}'", 11);
        reject<ParseError>(scope, "x=2", "Expected ';'", 4);
        expect(scope, "let x=3;", "");
    } else if (test == "limits") {
        reject<ParseError>(scope, std::string(129, '{'), "nesting", 129);
        std::string program;
        for (int i = 0; i < 1100; ++i) program += "1+2;";
        expect(scope, program, "");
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
