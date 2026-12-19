# Nova

Nova is a C++17 learning project to build a tree-walk interpreter for `.nova` programs from scratch. Version 0.1.0-dev only displays a banner. File execution and the interactive prompt are planned for milestone 08.

## Build and check

From the project root in Ubuntu WSL with GCC, CMake, Make and CTest (tested with GCC 15.2.0 and CMake 4.2.3), run

```sh
cmake -S . -B build
cmake --build build
./build/nova
ctest --test-dir build --output-on-failure
```

Expected output from Nova

```text
Nova Programming Language
Version 0.1.0-dev
Interpreter under development.
```

The startup test checks the output and exit status. Generated files stay in `build/`. Source lives in `src/`, future headers in `include/`, demonstrations in `examples/` and checks in `tests/` (unit, integration and sample programs).

## Project guide

- [Progress](docs/PROGRESS.md) and [roadmap](docs/PROJECT_PLAN.md)
- [Language](docs/LANGUAGE_SPEC.md) and [architecture](docs/ARCHITECTURE.md)
- [Learning notes](docs/LEARNING_NOTES.md) and [manual Git workflow](docs/GIT_GUIDE.md)

The conceptual reference is Robert Nystrom’s [Crafting Interpreters](https://craftinginterpreters.com/), chapters 1–11.
