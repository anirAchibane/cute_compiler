# CUTE Compiler

CUTE is a small, integer-only BASIC dialect. Its compiler, `ttc`, is written in C++17 and translates `.cute` source files into 32-bit RISC-V assembly using the RV32IM instruction set. The bundled RARS simulator assembles and runs the generated `.s` files. The compiler exposes its tokens, syntax tree, and intermediate representation so you can follow a program through the pipeline.

## Build and run

Run the commands below from the repository root on macOS or Linux. You need a C++17 compiler available as `c++` and a Java runtime available as `java`. The RARS JAR is included in `tools/`.

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra src/*.cpp -o build/ttc
./build/ttc -O0 examples/first.cute -o build/first.s
java -jar tools/rars1_6.jar nc me sm ae1 se1 build/first.s
```

[The first example](examples/first.cute) prints `14` followed by a newline.

```basic
LET x = 2 + 3 * 4
PRINT x
```

`-O0` is the current optimization level and the default. Use `-o` to choose an assembly path. With no `-o`, the compiler writes the `.s` file next to the source, replacing the source extension. Compilation errors go to standard error with one-based line and column numbers, and `ttc` returns a nonzero status.

## The CUTE language

Keywords are uppercase and variable and label names are case-sensitive. Names start with a letter and may contain letters, digits, and underscores. Each statement, block header, and block terminator occupies its own line. Blank lines and `#` comments are allowed. Inside a string, `#` is literal text.

| Construct | What it does |
| --- | --- |
| `LET name = expression` | Introduces or updates a global integer variable. |
| `INPUT name` | Reads one signed integer into a new or existing variable. |
| `PRINT expression` or `PRINT "text"` | Prints an integer or a double-quoted string, followed by a newline. |
| `IF condition THEN` … `ENDIF` | Runs the body when the condition is true. |
| `WHILE condition REPEAT` … `ENDWHILE` | Checks the condition before each iteration and runs the body while it is true. |
| `LABEL name` and `GOTO name` | Define a program-wide label and jump to it. Forward and backward jumps are supported. |

- **Expressions** use signed 32-bit integers. Unary `+` and `-` bind first, then `*` and `/`, then binary `+` and `-`. Binary operators at the same precedence associate left. Arithmetic wraps to 32 bits, and signed division truncates toward zero. Division by zero returns `-1`. Dividing `-2147483648` by `-1` returns `-2147483648`.
- **Conditions** use one signed comparison between two integer expressions. The operators are `==`, `!=`, `<`, `<=`, `>`, and `>=`. Use `=` for assignment and `==` for equality. `IF` and `WHILE` blocks can be nested.
- **Names** follow source order. Introduce a variable with `LET` or `INPUT` before reading it. A `LET` checks its right-hand side before introducing its target. Variable slots start at zero even when a jump skips the first assignment. Labels have their own namespace, and each jump must resolve to a unique label definition.

See [LANGUAGE.md](LANGUAGE.md) for the full language rules.

## Compilation stages

The [driver](src/main.cpp) passes each stage’s result to the next stage.

| Stage | Input → output | Responsibility |
| --- | --- | --- |
| [Lexical analysis](src/lexer.cpp) | Source text → tokens | Recognizes keywords, names, literals, operators, and line boundaries with source locations. |
| [Parsing](src/parser.cpp) | Tokens → [abstract syntax tree](src/ast.hpp) | Builds the statement and expression tree, applying operator precedence and matching block terminators. |
| [Semantic analysis](src/semantic.cpp) | AST → checked AST and symbol table | Checks variable introductions, resolves labels, and validates signed integer literals. |
| [IR generation](src/ir_generator.cpp) | Checked AST and symbols → [three-address IR](src/ir.hpp) | Lowers expressions into operations with temporary results and lowers control flow into labels, branches, and jumps. |
| [RISC-V emission](src/riscv_emitter.cpp) | IR → RV32IM assembly | Allocates static storage, emits arithmetic and control flow, and uses RARS services for input, output, and exit. |

The planned `-O1` stage would optimize the IR before RISC-V emission.

### Inspect intermediate results

Each dump mode prints to standard output and stops after its corresponding stage. Use one dump mode per invocation.v
```sh
./build/ttc --tokens examples/first.cute
./build/ttc --ast examples/first.cute
./build/ttc --ir examples/first.cute
```

The IR for the first example shows the multiplication before the addition.

```text
%t0 = mul 3, 4
%t1 = add 2, %t0
x = copy %t1
print_int x
```

## Testing

### End-to-end regression suite

```sh
sh tests/test_compiler.sh
```

The [regression script](tests/test_compiler.sh) builds `ttc` in a temporary directory with warnings treated as errors. Set `CXX` to choose a different C++ compiler. The script compares compiler dumps and RARS program output against expected results, including signed arithmetic, input and strings, all six comparisons, nested blocks, and jumps. It also checks that invalid source and invalid command-line arguments produce errors. A successful run ends with `Compiler and RARS tests passed`.

### Individual compiler stages

The C++ tests can run without Java. Build them from the repository root. Run the lexer test from `build/` so it can find its relative source fixture.

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -Werror -Isrc \
    src/lexer.cpp tests/test_lexer.cpp -o build/test_lexer
(cd build && ./test_lexer)

c++ -std=c++17 -Wall -Wextra -Werror -Isrc \
    src/lexer.cpp src/parser.cpp src/semantic.cpp \
    tests/test_semantic.cpp -o build/test_semantic
./build/test_semantic

c++ -std=c++17 -Wall -Wextra -Werror -Isrc \
    src/lexer.cpp src/parser.cpp src/semantic.cpp src/ir_generator.cpp \
    tests/test_ir_generator.cpp -o build/test_ir_generator
./build/test_ir_generator
```

### Run the full-language examples

After building `ttc`, run [demo.cute](examples/demo.cute) to see input, a countdown loop, conditional text output, and a forward jump. Input `3` prints `six` and `6` on separate lines. Input `0` prints only `0`.

```sh
./build/ttc examples/demo.cute -o build/demo.s
printf '3\n' | java -jar tools/rars1_6.jar nc me sm ae1 se1 build/demo.s
```

[final_test.cute](examples/final_test.cute) is a self-checking program that combines the language features. Enter an integer from `-5` to `5`. Inputs `3` and `-3` both produce a sum of `6`, one interior term, and two visits to the backward-jump loop. The program ends with `PASS` when its checks succeed. To compare exact output for input `3`, run the following commands.

```sh
./build/ttc -O0 examples/final_test.cute -o build/final_test.s
printf '3\n' | java -jar tools/rars1_6.jar nc me sm ae1 se1 build/final_test.s > build/final_test.out
diff -u - build/final_test.out <<'EXPECTED'
CUTE # final test
Sum
6
Interior terms
1
Backward jump count
2
PASS
EXPECTED
```

An empty `diff` means standard output matched exactly. The `me` flag keeps RARS messages on standard error so the output file contains only the CUTE program’s output.
