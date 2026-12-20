# Nova language specification

## Current lexer behavior

Source files and interactive submissions use the same grammar. Each file or complete submission is parsed before execution. Interactive variables persist across submissions. Use semicolons to finish simple statements. The terminal commands `:quit` and `:cancel` are reserved on their own lines in interactive and piped input only.

- Identifiers follow `[A-Za-z_][A-Za-z_0-9]*`. Keywords are case-sensitive whole words. Reserved words are let, print, if, else, while, for, break, continue, fun, return, true, false and null. Library names remain identifiers.
- Numbers use digits with an optional decimal fraction containing at least one digit after the dot. Signs are separate tokens. Exponents are unsupported. The parser converts number tokens to doubles and rejects out-of-range values.
- Double-quoted strings occupy one physical line. Supported escapes are `\n`, `\t`, `\r`, `\"` and `\\`.
- All operators and delimiters used below are recognized. Paired operators take priority. A single & or | is an error.
- Whitespace, // comments through the end of a line and /* comments through the first */ are skipped. Block comments do not nest.
- Lines and byte columns start at one. Tabs occupy one column. CRLF, CR and LF each count as one line ending. Successful input ends with one End token. The first error stops scanning. Unfinished strings and comments point to their opener, invalid escapes to the backslash.

## Errors and recovery

Lexical and syntax errors prevent execution of the entire file or pending submission. A runtime error stops the current execution while retaining earlier output and changes to surviving variables. Local scopes unwind. The REPL accepts a new submission after an error. An incomplete submission at end of input reports a source error.

## Current expression syntax

The library parses one expression ending at the end of input. Statements and semicolons are outside this entry point. From highest to lowest precedence, the supported forms are

1. Literals, identifiers, parenthesized expressions and array indexing
2. Prefix `!` and `-`
3. `*`, `/` and `%`
4. `+` and `-`
5. `<`, `<=`, `>` and `>=`
6. `==` and `!=`
7. `&&`
8. `||`
9. `=`

Binary operators group to the left except assignment, which groups to the right and requires an identifier or indexed element as its target. The first syntax error stops parsing. To bound stack use, a single expression permits up to 256 active expression calls and 1,024 combined infix and indexing operations.

## Scalar values in the C++ library

The library can construct and format four kinds of values. Formatting adds no trailing newline.

| Type | Display |
| --- | --- |
| Null | `null` |
| Boolean | `true` or `false` |
| Number | General decimal format with enough precision to recover the stored double. Both signs of zero display as `0`. |
| String | Decoded text without surrounding quotes. Embedded tabs and newlines are preserved. |

Very large or small numbers can display in scientific notation. This display format is separate from the accepted source syntax.

## Expression evaluation

- Unary minus, subtraction, multiplication, division and remainder require numbers. Addition accepts two numbers or joins two strings. No implicit conversions occur.
- Division uses floating-point arithmetic. Remainder uses a quotient truncated toward zero, so `-5.5 % 2` yields `-1.5`. Division and remainder reject either sign of zero as the divisor. Non-finite arithmetic results raise an overflow error.
- Ordering requires numbers. Equality compares values of the same type exactly. Different types compare unequal, and null equals null.
- Logical operators require booleans. Evaluation proceeds left to right. A false left operand of `&&` or a true left operand of `||` skips the right operand entirely.
- Runtime errors include the offending operator location. Undefined variables and duplicate declarations point to the name.

## Statements and scopes

A program contains zero or more statements. Declarations, expression statements and print statements end in semicolons. A block encloses statements in braces and needs no semicolon. Blocks, conditionals and loops share a nesting limit of 128 levels. Syntax errors prevent the entire program from running. Runtime errors stop execution and preserve earlier effects.

### Variables

    let x = 10;
    let name = "Nova";
    let active = true;
    let empty = null;

    x = 20;

Nova is dynamically typed.

Variables must be declared before use.

A declaration requires an initializer. The initializer runs before the new binding becomes visible, so it can read an outer variable of the same name. A duplicate in the current scope fails before its initializer runs. Assignment updates the nearest existing binding and returns the assigned value. An expression statement discards its result.

### Printing

`print(expression);` writes the formatted value and a newline.

### Block Scoping

    let x = 10;

    {
        let x = 20;
        print(x);
    }

    print(x);

Expected output:

    20
    10

A block's local names disappear on exit, including after an error. Assignments to outer names persist.

### Conditional Statements

    let age = 18;

    if (age >= 18) {
        print("Adult");
    } else {
        print("Minor");
    }

Conditions must be parenthesized and evaluate to a boolean. Only the selected branch runs. An optional else binds to the nearest unmatched if, allowing else-if chains. A branch or loop body can be a block or a single statement. Declarations in a body require braces.

### While Loops

    let i = 0;

    while (i < 5) {
        print(i);
        i = i + 1;
    }

The condition is checked before each iteration, including the first. Each execution of a braced body creates a fresh scope. A non-boolean condition raises a runtime error at the controlling keyword.

### For Loops

    for (let i = 0; i < 5; i = i + 1) {
        print(i);
    }

The initializer runs once. A variable declared there belongs to the loop and is visible in its condition, increment and body. Its binding disappears when the loop exits. An assignment initializer can update an existing outer binding.

All three clauses are optional. Both semicolons are required. An omitted condition acts as true. An explicit condition must evaluate to a boolean.

The increment runs after a completed iteration and after `continue`, before the next condition check.

### Break and Continue

    for (let i = 0; i < 10; i = i + 1) {
        if (i == 3) {
            continue;
        }

        if (i == 7) {
            break;
        }

        print(i);
    }

Both statements target the innermost loop. The parser rejects them outside a loop, even in unreachable code.

`break;` exits immediately without running the increment. In a while loop, `continue;` jumps to the condition check.

### Arrays

    let items = [];
    let values = [1, "Nova", true, null];
    let matrix = [[1, 2], [3, 4]];
    let row = matrix[1];
    row[0] = 30;
    print(matrix); // [[1, 2], [30, 4]]

Array elements are evaluated from left to right. Indexes start at zero and must be non-negative whole numbers smaller than the length. Reading or writing an invalid index raises a runtime error. Indexed assignment evaluates the target and index once before the right side and returns the assigned value.

Assignment shares the same mutable array. Equality compares array identity, so two separate empty arrays compare unequal. A write that would create a direct or indirect cycle raises an error before storing the new element.

Printing uses brackets and comma-separated values. Strings display without quotes. The formatter uses an ellipsis beyond 256 nested arrays or 100,000 expanded elements to bound repeated expansion.

## Planned language extensions

### Additional runtime types

Callable values are planned. Array utilities `len`, `push` and `pop` will be introduced with the standard library.

### Operator Precedence

From highest to lowest:

1. Grouping, function calls and array indexing.
2. Unary operators.
3. Multiplication, division and modulo.
4. Addition and subtraction.
5. Comparison operators.
6. Equality operators.
7. Logical AND.
8. Logical OR.
9. Assignment.

Assignment must be right-associative.

Ordinary binary arithmetic operators must be left-associative.

Reject invalid assignment targets.

### Comments

Support single-line comments:

    // This is a comment

Support block comments:

    /* This is a
       multiline comment */

Report unterminated block comments.

### Strings

Support double-quoted strings.

Support basic escape sequences:

- Newline.
- Tab.
- Quotation mark.
- Backslash.
- Carriage return.

Report invalid escape sequences and unterminated strings.

### User-Defined Functions

Use a readable function declaration syntax:

    fun add(a, b) {
        return a + b;
    }

    print(add(10, 20));

Expected output:

    30

Support:

- Function declarations.
- Parameters.
- Arguments.
- Function calls.
- Return statements.
- Functions without explicit return values.
- Nested function declarations.
- Functions as first-class values.

A function without an explicit return should return null.

Validate argument counts.

Reject return statements outside functions.

### Recursion

Support recursive function calls.

Example:

    fun factorial(n) {
        if (n <= 1) {
            return 1;
        }

        return n * factorial(n - 1);
    }

    print(factorial(5));

Expected output:

    120

Mutual recursion depends on the final declaration rules.

Implement a reasonable call-depth limit to prevent uncontrolled native stack exhaustion.

### Closures

Implement lexical closures that capture variables from their defining environment.

Example:

    fun makeCounter() {
        let count = 0;

        fun increment() {
            count = count + 1;
            return count;
        }

        return increment;
    }

    let counter = makeCounter();

    print(counter());
    print(counter());
    print(counter());

Expected output:

    1
    2
    3

Ensure separate closure instances maintain independent captured state.

Ensure captured variables remain available after their defining function returns.

Names bind to declarations in the defining lexical scope. See the [architecture](ARCHITECTURE.md) for lifetime considerations.

### User Input

Support:

    let name = input("Enter your name: ");

    print("Hello, " + name);

Input should return a string.

Handle end-of-input gracefully.

### Standard Library

Implement a small but useful standard library.

Suggested functions:

Type and conversion:

    type(value)
    str(value)
    num(value)
    bool(value)

Strings and arrays:

    len(value)
    push(array, value)
    pop(array)

Mathematics:

    abs(number)
    min(a, b)
    max(a, b)
    sqrt(number)
    pow(base, exponent)
    floor(number)
    ceil(number)
    round(number)

Input:

    input(prompt)

Argument counts, conversions, type errors and mathematical domain errors will be specified as each function becomes available.
