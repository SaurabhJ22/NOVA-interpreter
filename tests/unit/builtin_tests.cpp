#include "interpreter.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include <iostream>
#include <sstream>

namespace {
using namespace nova;

std::string run(std::string_view source) {
    Environment globals;
    std::ostringstream output;
    execute(parseProgram(tokenize(source)), globals, output);
    return output.str();
}

void expect(std::string_view source, std::string_view expected) {
    const auto actual = run(source);
    if (actual != expected) throw std::runtime_error("Unexpected output: " + actual);
}

void reject(std::string_view source, std::string_view reason) {
    try {
        run(source);
    } catch (const RuntimeError& error) {
        if (std::string_view(error.what()).find(reason) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected runtime error for " + std::string(source));
}

void test(std::string_view name) {
    if (name == "types") {
        expect(R"(fun f(){} print([type(1),type(""),type(true),type(null),
                                   type([]),type(f),type(len)]);)",
               "[number, string, boolean, null, array, function, function]\n");
    } else if (name == "conversions") {
        expect(R"(print("x="+str(2.5)); print(str([true,null]));
                  print([num("-2.5"),num(true),num(false),num(4)]);
                  print([bool(0),bool(-1),bool("true"),bool("false"),bool(true)]);)",
               "x=2.5\n[true, null]\n[-2.5, 1, 0, 4]\n[false, true, true, false, true]\n");
    } else if (name == "invalid_conversions") {
        for (auto source : {R"(num("1a");)", R"(num("");)", R"(num("nan");)",
                            R"(num("1e500");)", "num(null);", "num([]);",
                            R"(bool("yes");)", "bool(null);", "bool([]);"}) {
            reject(source, "Cannot convert");
        }
    } else if (name == "arrays") {
        expect(R"(let a=[]; let b=a; print(push(b,5)); push(a,[1,2]);
                  print(len(b)); print(pop(b)); print(a); print(len("Nova"));)",
               "1\n2\n[1, 2]\n[5]\n4\n");
        expect("let a=[0]; a[0]=push(a,7); print(a);", "[2, 7]\n");
    } else if (name == "invalid_arrays") {
        reject("pop([]);", "empty");
        reject("push(1,2);", "array");
        reject("pop(false);", "array");
        reject("len(null);", "string or array");
        reject("let a=[]; push(a,a);", "Cyclic");
        reject("let a=[]; let b=[a]; push(a,b);", "Cyclic");
        reject("let a=[0]; a[0]=pop(a);", "out of bounds");
    } else if (name == "math") {
        expect("print([abs(-1),min(3,2),max(3,2),sqrt(16),pow(2,3)]);",
               "[1, 2, 3, 4, 8]\n");
        expect("print([floor(-1.2),ceil(-1.2),round(2.5),round(-2.5)]);",
               "[-2, -1, 3, -3]\n");
    } else if (name == "domains") {
        reject("sqrt(-1);", "non-negative");
        reject("pow(-1,0.5);", "Invalid");
        reject("pow(10,500);", "overflow");
        reject("pow(0,-1);", "Invalid");
        reject("max(1,true);", "numeric");
        reject("input(1);", "prompt");
    } else if (name == "arity") {
        for (auto fn : {"type","str","num","bool","len","push","pop","abs","min",
                        "max","sqrt","pow","floor","ceil","round","input"}) {
            reject(std::string(fn) + "();", "arguments");
        }
        reject("str(1,2);", "arguments");
    } else if (name == "callable") {
        expect("fun apply(f,x){return f(x);} print(apply(abs,-3)); print(abs);",
               "3\n<builtin abs>\n");
        expect("let f=len; {let len=3; print(len);} print(f([1,2]));", "3\n2\n");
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
