#include "interpreter.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include <fstream>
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
    if (test == "closure_cleanup") {
        std::weak_ptr<Function> retained;
        {
            Environment session;
            expect(session, "fun make(){fun f(){return f;}return f;} let fn=make();", "");
            const auto value = evaluate(parseExpression(tokenize("fn")), session);
            retained = std::get<FunctionPtr>(value);
        }
        if (!retained.expired()) throw std::runtime_error("Closure survived session teardown");
    } else if (test == "capture") {
        expect(scope, R"(
            fun pair(n){
                fun inc(){n=n+1;}
                fun read(){return n;}
                return [inc,read];
            }
            let a=pair(0); let b=pair(10);
            a[0](); a[0](); b[0]();
            print(a[1]()); print(b[1]());)", "2\n11\n");
    } else if (test == "lexical") {
        expect(scope, R"(
            let x="global";
            fun read(){return x;}
            fun caller(x){return read();}
            print(caller("caller"));
            {fun show(){print(x);} show(); let x="local"; show();}
            fun outer(x){fun mid(){fun inner(){return x;} return inner;} return mid;}
            print(outer("captured")()());)", "global\nglobal\nglobal\ncaptured\n");
    } else if (test == "first_class") {
        expect(scope, R"(
            fun twice(f,x){return f(f(x));}
            fun inc(x){return x+1;}
            let a=inc; print(a==inc); print(a==twice);
            print(twice(a,3)); print([a]);)", "true\nfalse\n5\n[<fun inc>]\n");
    } else if (test == "local_recursion") {
        expect(scope, R"(
            fun make(){fun sum(n){if(n==0)return 0;return n+sum(n-1);} return sum;}
            let f=make();)", "");
        expect(scope, "print(f(5));", "15\n");
    } else if (test == "boundary") {
        reject<ParseError>(scope, "while(true){fun f(){break;}}", "outside a loop", 21);
        reject<ParseError>(scope, "for(;;){fun f(){continue;}}", "outside a loop", 17);
        expect(scope, "fun stop(){while(true){break;}return 3;} print(stop());", "3\n");
    } else if (test == "call_recovery") {
        expect(scope, "let x=8; fun bad(x){return 1/x;} fun wrap(){return bad(0);}", "");
        reject<RuntimeError>(scope, "wrap();", "Division", 29);
        expect(scope, "print(x); print(bad(2));", "8\n0.5\n");
    } else if (test == "functions") {
        expect(scope, "fun add(a,b){return a+b;} print(add(1,add(2,3)));", "6\n");
        expect(scope, "fun empty(){} fun stop(){return; print(1);} print(empty()); print(stop());",
               "null\nnull\n");
        expect(scope, "fun show(x){print(x);} show(41);", "41\n");
    } else if (test == "recursion") {
        expect(scope, R"(
            fun even(n){if(n==0)return true; return odd(n-1);}
            fun odd(n){if(n==0)return false; return even(n-1);}
            print(even(10)); print(odd(5));)", "true\ntrue\n");
    } else if (test == "call_errors") {
        expect(scope, "fun id(x){return x;}", "");
        reject<RuntimeError>(scope, "id();", "Expected 1", 3);
        reject<RuntimeError>(scope, "id(1,2);", "got 2", 3);
        reject<RuntimeError>(scope, "42();", "not callable", 3);
        reject<ParseError>(scope, "return 1;", "outside a function", 1);
        reject<ParseError>(scope, "fun f(x,x){}", "Duplicate parameter", 9);
        reject<ParseError>(scope, "id(1;", "after arguments", 5);
    } else if (test == "depth") {
        expect(scope, "fun deep(n){if(n==0)return 0;return deep(n-1);}", "");
        reject<RuntimeError>(scope, "deep(100);", "depth limit", 41);
        expect(scope, "print(deep(3));", "0\n");
    } else if (test == "return_loop") {
        expect(scope, "fun find(){for(let i=0;;i=i+1){if(i==3)return i;}} print(find());", "3\n");
    } else if (test == "array_literals") {
        expect(scope, R"(print([]); print([1+2, "Nova", true, null, [false]]);)",
               "[]\n[3, Nova, true, null, [false]]\n");
    } else if (test == "array_index") {
        expect(scope, "print(-[[1,2],[3,4]][1][0]*2); print([4,5,6][1+1]);", "-6\n6\n");
    } else if (test == "array_write") {
        expect(scope, "let a=[[0]]; let b=[1]; print(a[0][0]=b[0]=7); print([a,b]);",
               "7\n[[[7]], [7]]\n");
    } else if (test == "array_alias") {
        expect(scope, "let a=[0]; let b=a; b[0]=5; print(a); print(a==b); print(a==[5]);",
               "[5]\ntrue\nfalse\n");
        expect(scope, "b=[]; print(a); print(a!=b);", "[5]\ntrue\n");
    } else if (test == "array_order") {
        expect(scope, "let i=0; let a=[i=i+1,i=i+1]; a[i=i-2]=i+5; print(a);", "[5, 2]\n");
    } else if (test == "array_invalid") {
        for (const auto* input : {"[1][-1];", "[1][0.5];", "[1][true];", "[1][null];",
                                  R"([1]["0"];)"}) {
            reject<RuntimeError>(scope, input, "non-negative integer", 4);
        }
        reject<RuntimeError>(scope, "1[0];", "Only arrays", 2);
        reject<RuntimeError>(scope, "[][0];", "out of bounds", 3);
        reject<RuntimeError>(scope, "[1][9999999999999999999999];", "out of bounds", 4);
    } else if (test == "array_failed_write") {
        expect(scope, "let a=[1];", "");
        reject<RuntimeError>(scope, "a[1]=7;", "out of bounds", 2);
        reject<RuntimeError>(scope, "a[-1]=7;", "non-negative integer", 2);
        expect(scope, "print(a);", "[1]\n");
    } else if (test == "array_cycles") {
        expect(scope, "let a=[null]; let b=[a,a];", "");
        reject<RuntimeError>(scope, "a[0]=a;", "Cyclic", 2);
        reject<RuntimeError>(scope, "a[0]=b;", "Cyclic", 2);
        expect(scope, "print(b);", "[[null], [null]]\n");
    } else if (test == "array_syntax") {
        reject<ParseError>(scope, "[1,];", "Expected expression", 4);
        reject<ParseError>(scope, "[1 2];", "Expected ']'", 4);
        reject<ParseError>(scope, "a[];", "Expected expression", 3);
        reject<ParseError>(scope, "a[0;", "Expected ']'", 4);
    } else if (test == "array_depth") {
        std::ostringstream out;
        execute(parseProgram(tokenize("let a=[]; for(let i=0;i<300;i=i+1) a=[a]; print(a);")),
                scope, out);
        if (out.str().find("[...]") == std::string::npos) throw std::runtime_error("Depth limit");
    } else if (test == "for_counter") {
        expect(scope, "let i=9; for(let i=0;i<3;i=i+1) print(i); print(i);", "0\n1\n2\n9\n");
        expect(scope, "for(i=0;i<0;i=i+1) print(1/0); print(i);", "0\n");
    } else if (test == "for_continue") {
        expect(scope, R"(
            let i=0;
            for(;i<6;i=i+1) {
                if(i==1) {continue;}
                if(i==4) break;
                print(i);
            }
            print(i);)", "0\n2\n3\n4\n");
    } else if (test == "while_control") {
        expect(scope, R"(
            let n=0;
            while(true) {
                n=n+1;
                if(n<3) continue;
                print(n);
                break;
            })", "3\n");
    } else if (test == "for_optional") {
        expect(scope, "let i=0; for(;;){i=i+1; if(i==2) break;} print(i);", "2\n");
        expect(scope, "for(;i>0;) i=i-1; print(i);", "0\n");
    } else if (test == "mixed_loops") {
        expect(scope, R"(
            for(let i=0;i<2;i=i+1) {
                let j=0;
                while(j<5) {
                    j=j+1;
                    if(j==1) continue;
                    if(j==3) break;
                    print(i*10+j);
                }
                print(i);
            })", "2\n0\n12\n1\n");
    } else if (test == "for_scope") {
        expect(scope, R"(
            let x=9;
            for(let i=0;i<3;i=i+1) {
                {let x=i; if(i==0) continue; break;}
            }
            print(x);)", "9\n");
        reject<RuntimeError>(scope, "print(i);", "Undefined", 7);
        reject<RuntimeError>(scope, "for(let x=0;;x=1/0) {}", "Division", 17);
        expect(scope, "print(x);", "9\n");
    } else if (test == "invalid_control") {
        reject<ParseError>(scope, "break;", "outside a loop", 1);
        reject<ParseError>(scope, "if(false) {continue;}", "outside a loop", 12);
        reject<ParseError>(scope, "while(false) {}\n break;", "outside a loop", 2, 2);
        reject<ParseError>(scope, "for(;;){break}", "Expected ';'", 14);
    } else if (test == "invalid_for") {
        reject<RuntimeError>(scope, "for(;1;) break;", "boolean condition", 1);
        reject<ParseError>(scope, "for(;true) {}", "Expected ';'", 10);
        reject<ParseError>(scope, "for(;;1 {}", "Expected ')'", 9);
        reject<ParseError>(scope, "for(;;) let x=1;", "block", 9);
    } else if (test == "branches") {
        expect(scope, "if(false) print(1/0); if(true) print(1); else print(1/0);", "1\n");
        expect(scope, "if(false) {} else if(2>1) {print(2);} else print(3);", "2\n");
    } else if (test == "nested_if") {
        expect(scope, "if(true) if(false) print(1); else print(2);", "2\n");
        expect(scope, "if(false) {if(true) print(1);} else {print(3);}", "3\n");
    } else if (test == "loop") {
        expect(scope, "while(false) print(1/0); let i=0; while(i<3) i=i+1; print(i);", "3\n");
        expect(scope, "while(i>0){let x=i; i=i-1; print(x);}", "3\n2\n1\n");
        reject<RuntimeError>(scope, "print(x);", "Undefined", 7);
    } else if (test == "nested_loops") {
        expect(scope, R"(
            let i=0;
            while(i<2) {
                let j=0;
                while(j<3) {
                    if(j!=1) print(i*10+j);
                    j=j+1;
                }
                i=i+1;
            })", "0\n2\n10\n12\n");
    } else if (test == "conditions") {
        reject<RuntimeError>(scope, "  if(1) {}", "boolean condition", 3);
        reject<RuntimeError>(scope, "\nwhile(null) {}", "boolean condition", 1, 2);
        reject<RuntimeError>(scope, "let b=true; while(b) b=0;", "boolean condition", 13);
    } else if (test == "malformed") {
        reject<ParseError>(scope, "if true {}", "Expected '('", 4);
        reject<ParseError>(scope, "while(true {}", "Expected ')'", 12);
        reject<ParseError>(scope, "else {}", "Expected expression", 1);
        reject<ParseError>(scope, "if(true) let x=1;", "block", 10);
        reject<ParseError>(scope, "if(true) {} else", "Expected expression", 17);
    } else if (test == "printing") {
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
    try {
        if (argc == 3 && std::string_view(argv[1]) == "fibonacci") {
            std::ifstream file(argv[2]);
            if (!file) throw std::runtime_error("Cannot open Fibonacci example");
            std::ostringstream source;
            source << file.rdbuf();
            Environment scope;
            std::ostringstream output;
            execute(parseProgram(tokenize(source.str())), scope, output);
            std::cout << output.str();
            if (output.str() != "0\n1\n1\n2\n3\n5\n8\n13\n21\n34\n") {
                throw std::runtime_error("Unexpected Fibonacci output");
            }
        } else if (argc == 2) {
            run(argv[1]);
        } else {
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
