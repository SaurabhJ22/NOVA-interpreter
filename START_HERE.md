# Run Nova

If your folder contains CMakeLists.txt, you have source code. Follow the build instructions in README.md first.

For a binary package, extract the entire archive. Open a terminal inside the extracted folder containing bin and examples.

## Windows PowerShell

    .\bin\nova.exe --version
    .\bin\nova.exe examples\hello.nova
    .\bin\nova.exe

## Linux and macOS

    ./bin/nova --version
    ./bin/nova examples/hello.nova
    ./bin/nova

## First session

At the Nova prompt type the following line and press Enter.

    print(6 * 7);

Expect 42. Type `:quit` and press Enter to return to your shell.

Save a plain UTF-8 text file called hello.nova and replace examples/hello.nova in the command with your file's path. Quote paths containing spaces.

To use the command `nova` from other folders, add the extracted bin directory to your user PATH and reopen the terminal. Keep the extracted package in place.

Read docs/LANGUAGE_SPEC.md for syntax and built-ins. For docs/DEMO.md use the executable in bin instead of build and skip the build steps. This archive contains the runtime, examples and documentation. Use the source distribution for compilation and automated tests.
