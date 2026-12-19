# Nova architecture

Currently CMake builds src/main.cpp into nova. A separate CTest script runs it as a user would. Everything below is planned.

## 7. Interpreter Architecture

Implement a tree-walk interpreter.

Execution pipeline:

    Nova source code
          |
          v
        Lexer
          |
          v
        Tokens
          |
          v
        Parser
          |
          v
    Abstract Syntax Tree
          |
          v
    Lexical Resolver
          |
          v
      Interpreter
          |
          +--> Environment
          +--> Runtime Values
          +--> Callable Objects
          +--> Standard Library
          |
          v
        Output

The resolver can be introduced when needed for functions and closures.

### Lexer Responsibilities

- Read source code.
- Identify keywords.
- Identify identifiers.
- Identify literals.
- Identify operators and punctuation.
- Handle whitespace and comments.
- Track line and column positions.
- Generate an end-of-file token.
- Report lexical errors.

### Parser Responsibilities

- Consume tokens.
- Use recursive-descent parsing.
- Respect precedence and associativity.
- Construct expression and statement AST nodes.
- Parse declarations, control flow, arrays and functions.
- Detect malformed syntax.
- Provide useful syntax errors.

### AST Responsibilities

Represent expressions and statements clearly.

Possible expression nodes:

- Literal.
- Unary.
- Binary.
- Grouping.
- Variable.
- Assignment.
- Logical.
- Array literal.
- Array indexing.
- Indexed assignment.
- Function call.

Possible statement nodes:

- Expression statement.
- Print statement.
- Variable declaration.
- Block statement.
- If statement.
- While statement.
- For statement.
- Break statement.
- Continue statement.
- Function declaration.
- Return statement.

Choose a consistent AST ownership strategy.

Ensure function bodies and other AST nodes remain valid for functions and closures retained across REPL submissions.

### Interpreter Responsibilities

- Evaluate expressions.
- Execute statements.
- Perform runtime type checks.
- Manage control flow.
- Handle arrays.
- Execute functions.
- Support recursion and closures.
- Call built-in functions.
- Interact with environments.
- Report runtime errors.

### Environment Responsibilities

- Define variables.
- Retrieve variables.
- Reassign variables.
- Store runtime values.
- Manage nested scopes.
- Support lexical variable resolution.
- Preserve captured variables for closures.

### Resolver Responsibilities

When introduced:

- Track lexical scopes.
- Resolve variable references.
- Detect invalid local declarations.
- Track function contexts.
- Track loop contexts.
- Validate return, break and continue usage.
- Prevent incorrect variable binding in closures.

Use the simplest reliable implementation that satisfies the requirements.

### Proposed design decisions

Tree walking makes each execution step easy to trace. Each parser function handles one precedence level. Introduce a reusable C++ library target when unit tests need to call interpreter components directly.

Prefer unique ownership of child nodes. Retain a shared immutable syntax tree per submission while functions still reference its bodies and resolution data. This can keep unused nodes alive longer, but prevents a later REPL call from reading destroyed code.

Plan a std::variant for null, double, bool, string and handles to arrays and callables. Arrays share identity so edits through an alias remain visible. Use a map per scope with an enclosing scope link. Resolve names to their lexical scope before execution. Save and restore the active scope with an RAII guard even when execution exits early.

Closures need live bindings after a call ends. A function stored in its own captured environment can form an ownership cycle. Evaluate session-owned storage with non-owning handles for cyclic objects before M11–13. It simplifies cleanup at exit but may retain memory during long sessions. Test lifetime, recursion, cyclic formatting and independent counters before finalizing this choice.
