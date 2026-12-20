# Nova — Programming Language Interpreter

![C++17](https://img.shields.io/badge/C%2B%2B-17-2563eb)
![Version 0.1.1](https://img.shields.io/badge/version-0.1.1-7652bd)
![Tested on Linux x86-64](https://img.shields.io/badge/tested_on-Linux_x86__64-334155)
[![Local tests 135 passed](https://img.shields.io/badge/local_tests-135_passed-16835b)](#tests)

Nova is a dynamically typed programming language with a tree-walk interpreter written in C++17. Run a `.nova` file or try functions, arrays and closures in an interactive terminal.

[Try Nova](#quick-start) · [Verify the tests](#tests) · [Language reference](docs/LANGUAGE_SPEC.md) · [Demo guide](docs/DEMO.md)

![Nova terminal session showing square(5) returning 25 and an array updated to contain 1, 2, 3 and 16](docs/nova-session.svg)

## Quick start

### Linux x86-64 package

Check [GitHub Releases](https://github.com/SaurabhJ22/NOVA-interpreter/releases) for the Linux archive and its matching `.sha256` file. If the package is unavailable, use the source instructions below. From the folder containing both downloads, run

```sh
sha256sum -c Nova-0.1.1-linux-x86_64.tar.gz.sha256
tar -xzf Nova-0.1.1-linux-x86_64.tar.gz
cd Nova-0.1.1-linux-x86_64
./bin/nova examples/hello.nova
```

The checksum should report `OK`. The program prints `Hello, Nova!`. Run `./bin/nova` to start an interactive session.

### From source on Linux or Ubuntu WSL

With Git, CMake 3.20+, GCC 11+ and Make installed, run

```sh
git clone https://github.com/SaurabhJ22/NOVA-interpreter.git
cd NOVA-interpreter
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/nova examples/hello.nova
ctest --test-dir build --output-on-failure
```

If you already have the source, start at the first CMake command in the project folder. See [build from source](#build-from-source) for Windows and macOS.

### Try a function

Start `./build/nova` from the source build or `./bin/nova` from the extracted package. Enter each line and press Enter.

```nova
fun square(x) { return x * x; }
print(square(5));
```

Expected output

```text
25
```

Type `:quit` to exit.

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

## Run a binary package

Extract the archive for your operating system and CPU. Open a terminal in the extracted folder and run the command for your platform. See [START_HERE.md](START_HERE.md) for details.

| Platform | Run the sample | Interactive prompt |
| --- | --- | --- |
| Windows PowerShell | `.\bin\nova.exe examples\hello.nova` | `.\bin\nova.exe` |
| Linux or macOS | `./bin/nova examples/hello.nova` | `./bin/nova` |

Binary packages include the executable, examples and language documentation. No compiler or editor is needed to run them. A source ZIP requires a build first.

## Build from source

Use CMake 3.20 or newer for the commands below. Build on the target system.

| Platform | Build tools |
| --- | --- |
| Windows | Visual Studio 2022 Build Tools with Desktop development with C++, including the Windows SDK. Use Developer PowerShell. WSL is optional. |
| Linux | GCC 11 or newer and Make, or another compatible C++17 toolchain |
| macOS | Xcode Command Line Tools with Apple Clang and Make |

From the project root, run these commands on any platform.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The examples below use the default Linux and macOS Makefiles path, `./build/nova`. With the Visual Studio generator use `.\build\Release\nova.exe` in PowerShell. For single-configuration Windows generators use `.\build\nova.exe`. With Xcode use `./build/Release/nova`.

### Create a distributable archive

Run this in the extracted source folder on each target system.

```sh
cmake -P cmake/package.cmake
```

The script configures a Release build, runs the tests, then writes a ZIP on Windows or a tar.gz on Linux and macOS, plus a SHA-256 checksum, to `build/packages/`. Use the archive matching the local operating system and CPU. Build separately on Intel and Apple Silicon Macs for both architectures. The script does not sign, notarize or publish binaries.

On Linux, `cmake -DNOVA_STATIC_LINUX=ON -P cmake/package.cmake` requests static linking when the compiler and static libraries support it. The default Linux build uses the system runtime. Native Windows and macOS packages require verification on their respective platforms. Linux x86-64 was tested with GCC 15.2.0 and CMake 4.2.3.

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

Use `print(...);` for visible results. A continuation prompt means Nova needs more input. Type `:cancel` on a line by itself to discard an unfinished submission. Use `:quit` to exit on every platform. EOF also exits (Ctrl+D on Unix, Ctrl+Z followed by Enter in a Windows console). A complete statement runs immediately, so place `else` on the same line as the preceding closing brace.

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

**Last local check for Nova 0.1.1 on Linux x86-64** — 135 tests passed, 0 failed with GCC 15.2.0 and CMake 4.2.3. The badge records this manual run. It does not update automatically.

After building from source, run the suite from the project root.

```sh
ctest --test-dir build -C Release --output-on-failure
```

Expected summary for this version

```text
100% tests passed, 0 tests failed out of 135
```

The tests cover token sequences, escape handling, source positions, invalid input, operator precedence, associativity, tree ownership, arithmetic, short-circuit logic, variable lifetime, shadowing, scope recovery, runtime diagnostics, value formatting and file execution, interactive input and version output.

The [Fibonacci example](examples/fibonacci.nova) exercises a while loop, local declarations and reassignment. Run its integration test with verbose output to see the sequence.

```sh
ctest --test-dir build -C Release -R '^fibonacci$' -V
```

The [core language program](tests/programs/core.nova) runs through both the file and REPL entry points. The CLI tests compare output, error messages and process status.

## Reference

Robert Nystrom’s [Crafting Interpreters](https://craftinginterpreters.com/), chapters 1–11, is the conceptual reference for Nova’s design.


## Limitations

String lengths and source columns count bytes. Windows console text handling depends on the terminal encoding. An empty input line and end-of-input both return an empty string. Array cycles are rejected. Calls are limited to 64 active frames. Local functions capture visible bindings. Cyclic captures can retain memory until the session ends. See the architecture notes for ownership details.
