# Nova demonstration

Run from the source root in Linux or macOS. In Windows Developer PowerShell with Visual Studio, replace `./build/nova` with `.\build\Release\nova.exe`. If using a binary archive, skip compilation and testing and run `./bin/nova` or `.\bin\nova.exe`.

## 1. Build and verify

```sh
cmake -S . -B build
cmake --build build --config Release
./build/nova --version
ctest --test-dir build -C Release --output-on-failure
```

Check that the version is 0.1.1 and all tests pass. The C++ compiler builds the interpreter. Nova itself reads source text and executes a tree of statements.

## 2. Run a file

```sh
./build/nova examples/hello.nova
./build/nova examples/fibonacci.nova
```

[Hello](../examples/hello.nova) prints `Hello, Nova!`. [Fibonacci](../examples/fibonacci.nova) prints 0, 1, 1, 2, 3, 5, 8, 13, 21 and 34 on separate lines. Point out how the temporary variable saves the sum before either input changes.

## 3. Show state, precedence and recovery

Run `./build/nova` and enter each line separately.

```nova
let total = 10 + 20 * 3;
{ let total = 2; print(total); }
print(total);
print(total / 0);
print(total);
```

The first two outputs are 2 and 70. The error points to the slash. The next print still produces 70 because the session retained the global binding. Type `:quit` to leave. The intentional runtime error makes this session exit with code 70.

## 4. Demonstrate control flow and sharing

```sh
./build/nova examples/loops.nova
./build/nova examples/arrays.nova
```

[Loop control](../examples/loops.nova) skips 3 and stops at 7. The [array example](../examples/arrays.nova) prints `[[1, 2], [30, 4]]` and 60. Updating a row changes the matrix because both names refer to the same array.

## 5. Compare recursive calls and closures

```sh
./build/nova examples/factorial.nova
./build/nova examples/recursive_fibonacci.nova
./build/nova examples/closures.nova
```

[Factorial](../examples/factorial.nova) prints 120. [Recursive Fibonacci](../examples/recursive_fibonacci.nova) prints 55 for index 10. The earlier loop stopped at index 9. Each recursive invocation receives a fresh frame.

The [counter example](../examples/closures.nova) prints 1, 2, 3 and 1. The first three calls share a captured variable. The fourth uses a second counter with its own state.

## 6. Take input

Run `./build/nova examples/calculator.nova`. Enter `6`, `*` and `7` on separate lines. The [calculator](../examples/calculator.nova) uses input and numeric conversion to produce 42.

For a final interactive example, start Nova again and enter

```nova
let data = [4, 9];
push(data, 16);
print([len(data), sqrt(pop(data)), data]);
```

The result is `[3, 4, [4, 9]]`. Arguments and array elements are evaluated left to right. Type `:quit` to exit.

See the [language reference](LANGUAGE_SPEC.md) for precise behavior and [architecture notes](ARCHITECTURE.md) for implementation details and lifetime limits.
