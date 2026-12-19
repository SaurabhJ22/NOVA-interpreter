# Learning Nova

## 01 — From source to a running program

CMake reads CMakeLists.txt and generates build instructions in build/. The compiler translates src/main.cpp into an object file. The linker combines that file with the required library code to produce build/nova. Editing the source changes the next build. Running an old binary before rebuilding will still show the old message.

When you run ./build/nova, execution begins at main(). The adjacent quoted strings form one message. std::cout writes it to the terminal, each \n starts a new line, and return 0 tells the shell the program succeeded. The -dev suffix indicates a development build.

CTest runs tests/integration/startup.cmake. It checks the whole program, including the final newline, empty error output and exit code. A successful compile alone cannot detect a typo in the message.

Read chapters 1–3 of [Crafting Interpreters](https://craftinginterpreters.com/) for the language pipeline. Eventually the compiled C++ executable will read Nova text and walk a tree of instructions. Today it prints fixed text.

Can you explain why rebuilding matters, where the executable lives, and how a program can compile yet fail its test?
