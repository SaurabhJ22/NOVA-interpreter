# Nova architecture

## Current components

CMake builds the `nova` executable from [main.cpp](../src/main.cpp). It links to nova_core and dispatches file execution, interactive input, help and version requests. The separate `nova_core` library contains the lexer, expression parser, syntax tree definitions, scalar values and evaluator. The unit tests call the library directly, so scanning can be tested independently of command-line input.

### File and interactive input

File mode reads and parses the complete source before execution. The terminal loop retains one global environment and buffers lines until the lexer and parser can produce a complete program. An open block comment or a required token missing at end of input marks a diagnostic as incomplete. Only those diagnostics request another line. This keeps braces inside strings and comments from affecting continuation. Pending text is scanned again after each new line.

Each complete submission executes once. Errors discard the current input buffer and leave the environment available for later submissions. POSIX terminal detection controls banner and prompt visibility.

### Diagnostics

The lexer, parser and evaluator report typed exceptions with one-based byte positions. The command-line layer uses the original source to display the failing line and caret. It counts CRLF as one line break and expands tabs to four spaces. Byte columns can differ from terminal display widths for multibyte characters.

### Tokenization

[The lexer](../src/lexer.cpp) accepts a borrowed `std::string_view`. Each call to `nova::tokenize` starts with a fresh cursor and a vector of [tokens](../include/token.hpp).

1. The scanner records the start of the next token. Advancing the cursor updates line and column counters in one place.
2. Lookahead distinguishes related spellings such as `=` and `==`, or division and the start of a comment.
3. The scanner copies each lexeme into a token. Strings also retain their decoded contents. These copies let tokens outlive the input buffer.
4. A successful scan ends with one `End` token. Invalid input raises `LexError` with a position and message. The caller receives no partial stream.

### Syntax tree and ownership

[Expr](../include/ast.hpp) holds one of nine node types in a `std::variant`. A variable keeps its name token. Assignment stores the target name and owns the right-hand expression. A literal stores a value and its source position. A grouping stores the opening parenthesis position and one child. Unary and binary nodes keep their operator token, including its source location, and one or two children.

An expression statement or print statement owns the root expression directly. Recursive edges use `std::unique_ptr<Expr>` so each node has a fixed size and each child has one owner. Moving a tree transfers ownership. Destroying the root releases its descendants automatically. The [tree tests](../tests/unit/ast_tests.cpp) construct nodes by hand and inspect them after the source tokens go out of scope.

### Expression parsing

The [recursive-descent parser](../src/parser.cpp) uses precedence climbing. A prefix starts an expression with a literal, identifier, parenthesized expression or unary operator. A loop consumes infix operators at or above the current minimum precedence. For a left-associative operator the right side requires a higher precedence. Assignment allows equal precedence on the right, so `a=b=c` groups as `a=(b=c)`.

The parser borrows the token sequence during a call. The returned tree owns its data. Errors unwind partially built trees through their owning pointers.

### Scalar values

[Value](../include/value.hpp) is a variant of `std::monostate` (null), `double`, `std::string`, `bool` and a shared array handle. A literal owns its value, including any string storage. [formatValue](../src/value.cpp) uses locale-independent numeric conversion. It returns text without performing terminal I/O.

### Tree-walk evaluation

[The evaluator](../src/interpreter.cpp) recursively visits an expression and returns a Value. Literals supply values directly. Grouping delegates to the enclosed expression. Unary operators check one operand. Binary operators evaluate the left operand first so logical operators can skip the right subtree. RuntimeError carries the failing source position. The library leaves display and recovery to the caller.

### Programs and environments

The parser builds a complete vector of statements before execution begins. Each block owns a nested vector. The interpreter walks statements in order and sends print output to the caller's stream.

An [environment](../include/environment.hpp) stores bindings in a hash map. Each block creates a local environment with a non-owning pointer to the enclosing scope. The caller remains alive throughout the block. Lookup walks outward to the nearest binding for both reads and writes. Passing the current environment by reference keeps the caller's scope intact when an exception unwinds a block. This lifetime model will need extension for escaping closures.

### Control flow

Conditional and loop nodes own a condition expression and their nested statements. The parser completes the inner statement before checking for an optional else branch. The interpreter evaluates only the selected branch and checks each while condition again after its body completes. Iterations reuse the same syntax tree. A braced loop body creates a new local environment on each pass.

The parser passes loop context into nested statements. Blocks and branches propagate a control result (normal, break or continue) to the nearest loop. Each loop consumes that result, so an inner break leaves the outer loop running. A dedicated for node keeps the increment separate from the body. Its environment encloses the body and survives across iterations until the loop exits.

### Mutable arrays

The parser attaches each index to the expression on its left before handling binary operators. Indexed assignment owns the target and right-hand expression. The evaluator retains the selected array while evaluating the right-hand side, even if the expression rebinds the original name.

Arrays store vectors of values behind shared pointers. A write of another array checks whether the proposed child can reach the destination. This iterative traversal visits each shared array at most once and prevents ownership cycles. A formatting budget bounds repeated expansion of shared subarrays.

## Planned execution pipeline

```text
Source → Lexer → Tokens → Parser → Syntax tree → Resolver → Interpreter → Output
```

The resolver will associate names with lexical scopes and validate returns and loop control across function boundaries. The interpreter will extend expression evaluation with callable objects for user functions and built-ins.

### Ownership and lifetime

A function retained across interactive submissions could keep its original tree alive through a shared root. This avoids dangling references at the cost of retaining unused nodes.

The value variant could later include callable handles.

Closures can create cycles when a captured environment contains the function itself. Shared ownership alone cannot reclaim these cycles. Session-owned storage with non-owning handles would simplify cleanup at shutdown but could retain objects during long sessions. The runtime ownership model remains open.
