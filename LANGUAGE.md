# CUTE: Language Definition

## Syntax
- Keywords are uppercase and names are case-sensitive. Names begin with a letter and may contain letters, digits, and underscores.
- Each statement, block header, and block terminator uses its own line. The final line may end at EOF.
- Blank lines and `#` comments are allowed. Inside a quoted string, `#` is text.

## Values
- Signed 32-bit decimal integers
- Fractional & Out of range literal rejected
- -2147483648 a valid signed literal

## Arithmetic
- Operations in order of priority:
    - Unary signs bind
    - multiplication (*), Division (/)
    - Addition (+), Subtraction (-)
- Arithmetics wraps to 32 bits
- Signed division rounds towards 0
- Division by zero yields `-1`. Dividing `-2147483648` by `-1` yields `-2147483648`.

## Names
- All variables have global scope
- **LET** introduces or updates a variable. Its expression is checked before the target is introduced.
- **INPUT** introduces or updates a variable with the integer read from the user.
- A variable read requires an earlier introduction in source order. All allocated variables start at zero, including variables whose first assignment is skipped at runtime.

## Control & I/O
- Each condition compares two integer expressions using one signed comparison (`==`, `!=`, `<`, `<=`, `>`, or `>=`).
- `IF condition THEN` runs its body when the condition holds and closes with `ENDIF`.
- `WHILE condition REPEAT` checks its condition before each iteration and closes with `ENDWHILE`. Blocks can be nested.
- `LABEL name` defines a program-wide label. `GOTO name` can jump forward or backward. Label names are separate from variable names and each label must have exactly one definition.
- **PRINT** takes an integer expression or a double-quoted string and writes a trailing newline. Quoted strings stay on one line and backslashes are disallowed.
- **INPUT** reads one signed integer.

Note that this current version serves as an MVP, other features and improvements will be added subsequently.
