# Nova

Nova is a dynamically typed language with a tree-walk interpreter written in C++17. Run a `.nova` file or experiment in a terminal session.

```nova
let scores = [6, 8];
push(scores, 10);
let total = 0;
for (let i = 0; i < len(scores); i = i + 1) {
    total = total + scores[i];
}
print(total / len(scores));
```

This program prints `8`.

## Features and architecture

- Numbers, strings, booleans, null, mutable arrays and first-class functions
- Lexical scopes, reassignment, short-circuit logic, conditionals, while and for loops, break and continue
- Recursion, closures, terminal input and [16 built-in functions](docs/LANGUAGE_SPEC.md#standard-library)
- Source diagnostics with line, column and a caret marking the error

The lexer produces tokens. The recursive-descent parser builds a syntax tree. The interpreter walks that tree and stores variables in nested environments. See the [language specification](docs/LANGUAGE_SPEC.md) and [architecture](docs/ARCHITECTURE.md).

## Project layout

| Directory | Contents |
| --- | --- |
| `include/` | Public C++ headers for the interpreter library |
| `src/` | Interpreter, standard library and command-line entry point |
| `examples/` | Runnable Nova programs |
| `tests/` | Unit tests, integration tests and source fixtures |
| `docs/` | Language reference, architecture and [demonstration guide](docs/DEMO.md) |
| `build/` | Generated binaries and test artifacts |

## Build

Use Linux or Ubuntu WSL, a C++17 compiler with floating-point charconv support, CMake 3.16 or newer and a build tool such as Make. The commands below were tested in Ubuntu WSL with GCC 15.2.0 and CMake 4.2.3. No external lexer library or system-wide installation is required.

From the project root, run

```sh
cmake -S . -B build
cmake --build build
```

## Usage

Run the [Fibonacci example](examples/fibonacci.nova) from the project root.

```sh
./build/nova examples/fibonacci.nova
```

It prints the first ten terms, from 0 through 34, one per line. Use `./build/nova --help` for options or `./build/nova --version` for the version.

Run `./build/nova examples/loops.nova` to try [loop control](examples/loops.nova). The loop skips 3 and stops before 7, printing 0, 1, 2, 4, 5 and 6 on separate lines.

Run `./build/nova examples/arrays.nova` to see how [shared array references](examples/arrays.nova) work. Updating a row changes the matrix that contains it. The example also sums three numbers in a loop.

### Input and the standard library

Run `./build/nova examples/calculator.nova` and enter a number, an operator and a second number on separate lines. For a repeatable test, pipe the answers into the [calculator](examples/calculator.nova).

```sh
printf '6\n*\n7\n' | ./build/nova examples/calculator.nova
```

The final result is `42`. The calculator accepts one operation per run. Invalid numbers and division by zero produce runtime errors.

### Functions

Run the [factorial](examples/factorial.nova), [recursive Fibonacci](examples/recursive_fibonacci.nova) and [counter](examples/closures.nova) examples.

```sh
./build/nova examples/factorial.nova
./build/nova examples/recursive_fibonacci.nova
./build/nova examples/closures.nova
```

The first two print 120 and 55. The counter prints 1, 2, 3 and 1 on separate lines because each call to `makeCounter()` creates independent state.

### Interactive session

Run `./build/nova` without arguments. Enter the text after each prompt.

```text
nova> let n = 2;
nova> while (n > 0) {
 ...>     print(n);
 ...>     n = n - 1;
 ...> }
2
1
nova> print(n);
0
nova> :quit
```

Use `print(...);` for visible results. A continuation prompt means Nova needs more input. Type `:cancel` on a line by itself to discard an unfinished submission. Use `:quit` or Ctrl+D on an empty line to exit. A complete statement runs immediately, so place `else` on the same line as the preceding closing brace.

Piped input uses the same submission rules without prompts or a banner. Diagnostics go to standard error. Exit codes are 0 for success, 64 for incorrect arguments, 65 for source errors, 70 for runtime errors and 74 for input failures. A session retains the last error status even after successful submissions.

### Diagnostics

For example, entering `print(1/0);` reports the operator that failed.

```text
Runtime error at 1:8: Division by zero.
  print(1/0);
         ^
```

In a file, the diagnostic also identifies the path. In an interactive session, line numbers restart with each submission. A failed submission leaves the session available for further input.

## C++ library

To use the lexer in a C++ target linked to `nova_core`, include `lexer.hpp` and call

```cpp
const auto tokens = nova::tokenize("let x = 10;");
```

The result contains `Let`, `Identifier`, `Equal`, `Number`, `Semicolon` and `End` in order.

With `lexer.hpp`, `parser.hpp` and `interpreter.hpp` included, evaluate a single expression without a trailing semicolon.

```cpp
const auto tree = nova::parseExpression(nova::tokenize("10 + 20 * 3"));
const auto result = nova::evaluate(tree); // 70.0
```

The root is addition with a multiplication on its right. Syntax errors raise `nova::ParseError` with a line and column.

To execute statements in a C++ program, also include `<iostream>`. Reuse the environment to preserve variables across calls.

```cpp
nova::Environment globals;
const auto program = nova::parseProgram(nova::tokenize(
    "let x = 10; { let x = 20; print(x); } print(x);"));
nova::execute(program, globals, std::cout);
```

This prints `20` and then `10` on separate lines.

## Tests

Run the test suite from the project root.

```sh
ctest --test-dir build --output-on-failure
```

The tests cover token sequences, escape handling, source positions, invalid input, operator precedence, associativity, tree ownership, arithmetic, short-circuit logic, variable lifetime, shadowing, scope recovery, runtime diagnostics, value formatting and file execution, interactive input and version output.

The [Fibonacci example](examples/fibonacci.nova) exercises a while loop, local declarations and reassignment. Run its integration test with verbose output to see the sequence.

```sh
ctest --test-dir build -R '^fibonacci$' -V
```

The [core language program](tests/programs/core.nova) runs through both the file and REPL entry points. The CLI tests compare output, error messages and process status.

## Reference

Robert Nystrom’s [Crafting Interpreters](https://craftinginterpreters.com/), chapters 1–11, is the conceptual reference for Nova’s design.


## Limitations

String lengths and source columns count bytes. The REPL uses POSIX terminal detection. An empty input line and end-of-input both return an empty string. Array cycles are rejected. Calls are limited to 64 active frames. Local functions capture visible bindings. Cyclic captures can retain memory until the session ends. See the architecture notes for ownership details.
