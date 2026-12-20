# Nova language specification

## Source text

Source files and interactive submissions use the same grammar. Each file or complete submission is parsed before execution. Interactive variables persist across submissions. Use semicolons to finish simple statements. The terminal commands `:quit` and `:cancel` are reserved on their own lines in interactive and piped input only.

- Identifiers follow `[A-Za-z_][A-Za-z_0-9]*`. Keywords are case-sensitive whole words. Reserved words are let, print, if, else, while, for, break, continue, fun, return, true, false and null. Library names remain identifiers.
- Numbers use digits with an optional decimal fraction containing at least one digit after the dot. Signs are separate tokens. Exponents are unsupported. The parser converts number tokens to doubles and rejects out-of-range values.
- Double-quoted strings occupy one physical line. Supported escapes are `\n`, `\t`, `\r`, `\"` and `\\`.
- All operators and delimiters used below are recognized. Paired operators take priority. A single & or | is an error.
- Whitespace, // comments through the end of a line and /* comments through the first */ are skipped. Block comments do not nest.
- Lines and byte columns start at one. Tabs occupy one column. CRLF, CR and LF each count as one line ending. Successful input ends with one End token. The first error stops scanning. Unfinished strings and comments point to their opener, invalid escapes to the backslash.

## Errors and recovery

Lexical and syntax errors prevent execution of the entire file or pending submission. A runtime error stops the current execution while retaining earlier output and changes to surviving variables. Local scopes unwind. The REPL accepts a new submission after an error. An incomplete submission at end of input reports a source error.

## Expression syntax

The library parses one expression ending at the end of input. Statements and semicolons are outside this entry point. From highest to lowest precedence, the supported forms are

1. Literals, identifiers, parenthesized expressions, calls and array indexing
2. Prefix `!` and `-`
3. `*`, `/` and `%`
4. `+` and `-`
5. `<`, `<=`, `>` and `>=`
6. `==` and `!=`
7. `&&`
8. `||`
9. `=`

Binary operators group to the left except assignment, which groups to the right and requires an identifier or indexed element as its target. The first syntax error stops parsing. To bound stack use, a single expression permits up to 256 active expression calls and 1,024 combined infix, call and indexing operations.

## Scalar values in the C++ library

These four scalar types are available alongside arrays and functions. Formatting adds no trailing newline.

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

### User-Defined Functions

Declare a named function with `fun` followed by its parameters and a braced body.

    fun add(a, b) {
        return a + b;
    }

    print(add(10, 20));

Expected output:

    30

A function can be assigned, passed as an argument, stored in an array, nested or returned. Functions compare by identity and display as `<fun name>`. Parameter names must be unique. Calls require an exact argument count and evaluate arguments left to right. The first return exits the function, including from nested loops. A bare return or reaching the end yields null. Return is invalid outside a function. Loop control cannot cross a function boundary.

### Recursion

A function can call itself by name.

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

Global functions can call one another after both declarations have executed. Nested functions capture only local names visible at declaration time, including their own name.

Exceeding 64 active calls raises a runtime error.

### Closures

Closures capture mutable bindings in their defining environment.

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

Separate calls to the factory create independent counters. Functions from the same invocation share the captured state even after their defining call returns.

Names bind to declarations in the defining lexical scope. See the [architecture](ARCHITECTURE.md) for lifetime considerations.

## Standard library

The 16 built-ins are function values in the global environment. Pass them as arguments or store them in variables. Calling a function with the wrong number of arguments raises a runtime error before any argument is evaluated. Local declarations may shadow these names. A second declaration of the same name in the global environment is an error.

### Types and conversions

| Call | Result |
| --- | --- |
| `type(x)` | One of the strings `"number"`, `"string"`, `"boolean"`, `"null"`, `"array"` or `"function"`. |
| `str(x)` | The text that printing the value would produce, without an extra newline. |
| `num(x)` | Keeps a number, maps true to 1 and false to 0, or parses an entire finite numeric string. Decimal exponents in strings are allowed. Leading whitespace, leading plus, trailing text and out-of-range values fail. |
| `bool(x)` | Keeps a boolean, converts zero to false and other numbers to true, or accepts either exact string `"true"` or `"false"`. |

Unsupported conversions raise a runtime error. Conversions are explicit. For example, `if (bool(1)) print("yes");` is valid while `if (1)` fails its condition check.

### Strings and arrays

| Call | Result |
| --- | --- |
| `len(x)` | Number of bytes in a string or elements in an array. |
| `push(a, x)` | Appends x to array a and returns the new length. A cyclic array insertion fails. |
| `pop(a)` | Removes and returns the final element. An empty array raises an error. |

Mutations are visible through aliases. For indexed assignment the interpreter rechecks the destination after evaluating the right side. For example, with `let a = [1];`, the statement `a[0] = pop(a);` removes the item and then reports an invalid destination. The array remains empty.

### Mathematics

All arguments must be numbers. Invalid domains and non-finite results raise runtime errors.

| Call | Result |
| --- | --- |
| `abs(x)` | Absolute value |
| `min(x, y)` | Smaller argument |
| `max(x, y)` | Larger argument |
| `sqrt(x)` | Non-negative square root for x ≥ 0 |
| `pow(x, y)` | Real-valued x raised to y, when finite |
| `floor(x)` | Greatest integer no larger than x |
| `ceil(x)` | Least integer no smaller than x |
| `round(x)` | Nearest integer, with ties rounded away from zero |

### Terminal input

`input(prompt)` writes a string prompt without a newline, flushes output and reads one line of standard input. The result is a string with its line ending removed. An empty line and end-of-input both yield an empty string. A non-string prompt or a read failure raises a runtime error.

```nova
let name = input("Name: ");
print("Hello, " + name);
```

In an interactive session the next line belongs to the waiting input call. In file mode program text comes from the file and responses come from standard input.
