#include "interpreter.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <fstream>
#include <iostream>
#include <string>
#include <filesystem>
#ifdef _WIN32
#include <io.h>
#include <cstdio>
#else
#include <unistd.h>
#endif

namespace {
constexpr int usageError = 64;
constexpr int sourceError = 65;
constexpr int runtimeError = 70;
constexpr int inputError = 74;

constexpr auto banner = "Nova Programming Language\n"
                        "Version " NOVA_VERSION "\n";

constexpr auto help = "Usage: nova [file.nova | --help | --version]\n"
                      "Without a file, enter statements ending in ';' or blocks.\n"
                      "Use print(value); to display a result.\n"
                      "Use :cancel to discard pending input and :quit or end of input to exit.\n";

std::string diagnostic(std::string_view source, nova::Position position, const char* message) {
    // Match the lexer's treatment of LF, CR and CRLF as single line endings.
    for (std::size_t line = 1; line < position.line; ++line) {
        const auto end = source.find_first_of("\r\n");
        if (end == std::string_view::npos) return message;
        source.remove_prefix(end);
        source.remove_prefix(source.substr(0, 2) == "\r\n" ? 2 : 1);
    }
    const auto line = source.substr(0, source.find_first_of("\r\n"));
    std::string excerpt;
    std::string padding;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const unsigned char c = line[i];
        if (c == '\t') {
            excerpt += "    ";
            if (i + 1 < position.column) padding += "    ";
        } else {
            excerpt += (c < 32 || c == 127) ? '?' : line[i];
            if (i + 1 < position.column) padding += ' ';
        }
    }
    return std::string(message) + "\n  " + excerpt + "\n  " + padding + "^";
}

void run(const std::string& source, nova::Environment& globals) {
    const auto program = nova::parseProgram(nova::tokenize(source), source);
    nova::execute(program, globals, std::cout);
}

int runFile(const std::filesystem::path& filePath) {
    const std::string path = filePath.u8string();
    std::ifstream file(filePath, std::ios::binary);
    if (!file) {
        std::cerr << "Cannot open file: " << path << '\n';
        return inputError;
    }
    std::string source;
    std::string line;
    while (std::getline(file, line)) {
        source += line;
        if (!file.eof()) source += '\n';
    }
    if (file.bad() || !file.eof()) {
        std::cerr << "Cannot read file: " << path << '\n';
        return inputError;
    }

    // Accept UTF-8 files saved with a byte order mark by desktop editors.
    if (source.compare(0, 3, "\xEF\xBB\xBF") == 0) source.erase(0, 3);
    nova::Environment globals;
    try {
        run(source, globals);
    } catch (const nova::RuntimeError& error) {
        std::cerr << path << ": " << diagnostic(source, error.position, error.what()) << '\n';
        return runtimeError;
    } catch (const nova::LexError& error) {
        std::cerr << path << ": " << diagnostic(source, error.position, error.what()) << '\n';
        return sourceError;
    } catch (const nova::ParseError& error) {
        std::cerr << path << ": " << diagnostic(source, error.position, error.what()) << '\n';
        return sourceError;
    }
    return 0;
}

int repl() {
#ifdef _WIN32
    const bool interactive = _isatty(_fileno(stdin)) != 0;
#else
    const bool interactive = isatty(STDIN_FILENO) != 0;
#endif
    if (interactive) std::cout << banner;
    nova::Environment globals;
    std::string source;
    std::string line;
    std::string pendingError;
    int status = 0;

    while (true) {
        if (interactive) std::cout << (source.empty() ? "nova> " : " ...> ") << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == ":quit") return status;
        if (line == ":cancel") {
            source.clear();
            pendingError.clear();
            continue;
        }

        source += line;
        pendingError.clear();
        try {
            run(source, globals);
        } catch (const nova::LexError& error) {
            if (error.incomplete) pendingError = diagnostic(source, error.position, error.what());
            else {
                std::cerr << diagnostic(source, error.position, error.what()) << '\n';
                status = sourceError;
            }
        } catch (const nova::ParseError& error) {
            if (error.incomplete) pendingError = diagnostic(source, error.position, error.what());
            else {
                std::cerr << diagnostic(source, error.position, error.what()) << '\n';
                status = sourceError;
            }
        } catch (const nova::RuntimeError& error) {
            const auto& origin = error.source ? *error.source : source;
            std::cerr << diagnostic(origin, error.position, error.what()) << '\n';
            status = runtimeError;
        }
        if (!pendingError.empty()) {
            source += '\n';
            continue;
        }
        source.clear();
    }
    if (interactive) std::cout << '\n';
    if (std::cin.bad() || !std::cin.eof()) {
        std::cerr << "Cannot read standard input.\n";
        return inputError;
    }
    if (!pendingError.empty()) {
        std::cerr << pendingError << '\n';
        return sourceError;
    }
    return status;
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
#else
int main(int argc, char** argv) {
#endif
    if (argc == 1) return repl();
    const std::string arg = std::filesystem::path(argv[1]).u8string();
    if (argc != 2) {
        std::cerr << help;
        return usageError;
    }
    if (arg == "--help" || arg == "-h") {
        std::cout << help;
        return 0;
    }
    if (arg == "--version") {
        std::cout << banner;
        return 0;
    }
    if (arg.empty() || arg.front() == '-') {
        std::cerr << help;
        return usageError;
    }
    return runFile(argv[1]);
}
