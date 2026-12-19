# Nova language specification

Status after M01 — All syntax, examples and library functions below are planned. The executable only prints its startup banner. M02–09 cover the core language. M10–14 add advanced features. Update each section as tests establish behavior.

## 6. Nova Language Specification

The following specification is our proposed language design.

Maintain an accurate LANGUAGE_SPEC.md document throughout development.

Clearly distinguish planned features from implemented features.

### Variables

    let x = 10;
    let name = "Nova";
    let active = true;
    let empty = null;

    x = 20;

Nova is dynamically typed.

Variables must be declared before use.

Support reassignment and variable shadowing.

Report undefined variables and duplicate declarations within the same scope.

### Runtime Data Types

Nova should support:

- Numbers.
- Strings.
- Booleans.
- Null.
- Arrays.
- Callable values, including user-defined functions and built-in functions.

Use appropriate C++17 representations.

Consider std::variant for runtime values and smart pointers for recursive or shared objects.

Explain the representation and ownership strategy.

### Arithmetic Operators

    +
    -
    *
    /
    %

Support unary negation.

Support string concatenation using + for two strings.

Report invalid operand types.

Report division and modulo by zero.

### Comparison Operators

    ==
    !=
    <
    <=
    >
    >=

Define consistent equality semantics for all supported runtime types.

Initially restrict ordering comparisons to numbers.

Document the equality behavior of arrays and functions.

### Logical Operators

    &&
    ||
    !

Support short-circuit evaluation.

Require boolean operands for logical operations and boolean conditions for control-flow statements.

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

### Printing

    print("Hello, Nova!");
    print(10 + 20);

Print values in a readable format with a trailing newline.

Support printing arrays and readable representations of functions.

### Conditional Statements

    let age = 18;

    if (age >= 18) {
        print("Adult");
    } else {
        print("Minor");
    }

Support nested conditions and else-if chains.

### While Loops

    let i = 0;

    while (i < 5) {
        print(i);
        i = i + 1;
    }

### For Loops

    for (let i = 0; i < 5; i = i + 1) {
        print(i);
    }

Define the scope of variables declared in the initializer.

Ensure continue executes the increment expression before the next condition check.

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

Reject break and continue outside valid loop contexts.

A function declared or called inside a loop must not incorrectly break or continue its caller's loop.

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

Support lexical scoping and access to enclosing scopes.

Ensure scope restoration after errors, returns, break and continue.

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

### Arrays

Support array literals:

    let numbers = [10, 20, 30, 40];

Support zero-based indexing:

    print(numbers[0]);

Support element reassignment:

    numbers[1] = 99;

Support empty arrays:

    let items = [];

Support nested arrays:

    let matrix = [[1, 2], [3, 4]];

    print(matrix[1][0]);

Support arrays containing different runtime types.

Support useful operations through built-in functions:

    len(numbers);
    push(numbers, 50);
    pop(numbers);

Use reference semantics for mutable arrays and document aliasing behavior.

Validate array indexes.

Reject negative, fractional, non-numeric and out-of-bounds indexes.

Handle nested and cyclic array structures safely when formatting values. If cyclic references are unsupported, detect or explicitly restrict them and document the behavior.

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

Also test recursive Fibonacci and mutually recursive functions where supported by the documented declaration rules.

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

Implement correct lexical variable resolution rather than accidental dynamic scoping.

Consider a dedicated resolver or another well-explained lexical binding strategy.

Carefully design ownership of environments, functions and arrays.

Do not assume shared_ptr automatically solves all lifetime problems. Shared ownership can create reference cycles.

Avoid dangling references and uncontrolled ownership cycles wherever practical.

Document remaining memory-management limitations without introducing a full garbage collector.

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

Choose clear behavior for argument counts, argument types, invalid conversions and mathematical domain errors.

Document and test every implemented built-in function.

Do not add excessive standard library functions merely to increase the feature count.
