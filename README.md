# cute compiler

CUTE compiles an integer BASIC dialect to RV32IM assembly for RARS. It supports `LET`, arithmetic, integer `INPUT`, integer and string `PRINT`, `IF` and `WHILE` blocks, and `LABEL` and `GOTO`.

## Build and run

On macOS or Linux, build `ttc` from the repository root with a C++17 compiler and run the example with Java and the bundled RARS JAR.

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra src/*.cpp -o build/ttc
./build/ttc -O0 examples/first.cute -o build/first.s
java -jar tools/rars1_6.jar nc me sm ae1 se1 build/first.s
```

The example prints `14`. Assembly output defaults to a file next to the source with its extension replaced by `.s`. `-O0` is the default.

The full-language demo prints `six` and `6` on separate lines for input `3`. For input `0`, it prints `0`.

```sh
./build/ttc examples/demo.cute -o build/demo.s
printf '3\n' | java -jar tools/rars1_6.jar nc me sm ae1 se1 build/demo.s
```

Use a dump mode to inspect a specific stage.

```sh
./build/ttc --tokens examples/first.cute
./build/ttc --ast examples/first.cute
./build/ttc --ir examples/first.cute
```

Run the compiler and RARS regression checks with `sh tests/test_compiler.sh`.
