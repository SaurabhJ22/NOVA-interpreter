# Nova architecture

## Current components

CMake builds the `nova` executable from [main.cpp](../src/main.cpp). It links to nova_core and dispatches file execution, interactive input, help and version requests. The separate `nova_core` library contains the lexer, expression parser, syntax tree definitions, scalar values and evaluator. The unit tests call the library directly, so scanning can be tested independently of command-line input.

### File and interactive input

File mode reads and parses the complete source before execution. The terminal loop retains one global environment and buffers lines until the lexer and parser can produce a complete program. An open block comment or a required token missing at end of input marks a diagnostic as incomplete. Only those diagnostics request another line. This keeps braces inside strings and comments from affecting continuation. Pending text is scanned again after each new line.

Each complete submission executes once. Errors discard the current input buffer and leave the environment available for later submissions. Terminal detection uses _isatty on Windows and isatty on Linux and macOS. Windows receives paths through a wide-character entry point. File mode accepts a UTF-8 byte order mark.

### Diagnostics

The lexer, parser and evaluator report typed exceptions with one-based byte positions. The command-line layer uses the original source to display the failing line and caret. It counts CRLF as one line break and expands tabs to four spaces. Byte columns can differ from terminal display widths for multibyte characters.

### Tokenization

[The lexer](../src/lexer.cpp) accepts a borrowed `std::string_view`. Each call to `nova::tokenize` starts with a fresh cursor and a vector of [tokens](../include/token.hpp).

1. The scanner records the start of the next token. Advancing the cursor updates line and column counters in one place.
2. Lookahead distinguishes related spellings such as `=` and `==`, or division and the start of a comment.
3. The scanner copies each lexeme into a token. Strings also retain their decoded contents. These copies let tokens outlive the input buffer.
4. A successful scan ends with one `End` token. Invalid input raises `LexError` with a position and message. The caller receives no partial stream.

### Syntax tree and ownership

[Expr](../include/ast.hpp) holds one of ten node types in a `std::variant`. A variable keeps its name token. Assignment stores the target name and owns the right-hand expression. A literal stores a value and its source position. A grouping stores the opening parenthesis position and one child. Unary and binary nodes keep their operator token, including its source location, and one or two children.

An expression statement or print statement owns the root expression directly. Recursive edges use `std::unique_ptr<Expr>` so each node has a fixed size and each child has one owner. Moving a tree transfers ownership. Destroying the root releases its descendants automatically. The [tree tests](../tests/unit/ast_tests.cpp) construct nodes by hand and inspect them after the source tokens go out of scope.

### Expression parsing

The [recursive-descent parser](../src/parser.cpp) uses precedence climbing. A prefix starts an expression with a literal, identifier, parenthesized expression or unary operator. A loop consumes infix operators at or above the current minimum precedence. For a left-associative operator the right side requires a higher precedence. Assignment allows equal precedence on the right, so `a=b=c` groups as `a=(b=c)`.

The parser borrows the token sequence during a call. The returned tree owns its data. Errors unwind partially built trees through their owning pointers.

### Scalar values

[Value](../include/value.hpp) is a variant of `std::monostate` (null), `double`, `std::string`, `bool` and shared array or function handles. A literal owns its value, including any string storage. [formatValue](../src/value.cpp) uses locale-independent numeric conversion. CMake probes floating-point charconv support and selects a classic-locale stream fallback when needed. It returns text without performing terminal I/O.

### Tree-walk evaluation

[The evaluator](../src/interpreter.cpp) recursively visits an expression and returns a Value. Literals supply values directly. Grouping delegates to the enclosed expression. Unary operators check one operand. Binary operators evaluate the left operand first so logical operators can skip the right subtree. RuntimeError carries the failing source position. The library leaves display and recovery to the caller.

### Programs and environments

The parser builds a complete vector of statements before execution begins. Each block owns a nested vector. The interpreter walks statements in order and sends print output to the caller's stream.

An [environment](../include/environment.hpp) stores bindings in a hash map. Each block creates a local environment with a non-owning pointer to the enclosing scope. The caller remains alive throughout the block. Lookup walks outward to the nearest binding for both reads and writes. Passing the current environment by reference keeps the caller's scope intact when an exception unwinds a block.

### Control flow

Conditional and loop nodes own a condition expression and their nested statements. The parser completes the inner statement before checking for an optional else branch. The interpreter evaluates only the selected branch and checks each while condition again after its body completes. Iterations reuse the same syntax tree. A braced loop body creates a new local environment on each pass.

The parser passes loop context into nested statements. Blocks and branches propagate a control result (normal, break or continue) to the nearest loop. Each loop consumes that result, so an inner break leaves the outer loop running. A dedicated for node keeps the increment separate from the body. Its environment encloses the body and survives across iterations until the loop exits.

### Mutable arrays

The parser attaches each index to the expression on its left before handling binary operators. Indexed assignment owns the target and right-hand expression. The evaluator retains the selected array while evaluating the right-hand side, even if the expression rebinds the original name.

Arrays store vectors of values behind shared pointers. A write of another array checks whether the proposed child can reach the destination. This iterative traversal visits each shared array at most once and prevents ownership cycles. A formatting budget bounds repeated expansion of shared subarrays.

## Functions and lexical resolution

The parser builds a call node with a callee and ordered argument expressions. Calls and indexes can chain. Function declarations own immutable syntax through shared pointers. Definitions in the same input share source text for diagnostics after the input buffer is gone.

A [function value](../include/function.hpp) holds the declaration and a map of captured bindings. The interpreter resolves local names at declaration time by copying the visible binding map from inner to outer scopes. Each entry shares a mutable cell. Later declarations cannot change the chosen binding, while assignment changes the value seen by all closures sharing that cell. Global names are looked up at call time.

Each invocation creates a frame for parameters and local declarations. Lookup checks this frame, then the captured cells, then globals. Caller locals are never part of this chain. A return transfers its value directly to the call boundary, unwinding intermediate blocks and loops. Scope guards restore the call depth and output stream on errors.

### Lifetime limits

Capturing all visible local bindings simplifies lexical resolution but can retain unused data. A nested function may capture its own binding, including through arrays. The session keeps weak references to local functions and clears their captures on teardown. Cycles can remain allocated during a long session. Function values belong to their originating session. The interpreter has no garbage collector.

## Built-in functions

Each root environment registers the [standard library](../src/builtins.cpp) once. A built-in function carries a name and argument count in place of a user declaration. Both kinds of call validate the count and evaluate arguments from left to right. The built-in dispatcher receives values, the call position and the input and output streams. This keeps terminal reads separate from expression parsing.

Both indexed assignment and push use the same array cycle check. Indexed assignment holds the array handle and offset across evaluation of the right side. It checks the offset again before storing because pop may have shortened the array and push may have moved its storage.

## Test boundaries

Component tests inspect tokens, syntax tree shape and scalar formatting. Interpreter tests run source strings with a fresh environment and an output buffer. CLI tests run the executable with bounded timeouts, feed input through files and compare exit status, standard output and diagnostics. Examples used by the tests are also runnable from the terminal.
