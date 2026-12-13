#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT
compiler="$test_dir/ttc"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror src/*.cpp -o "$compiler"

run_rars() {
    if ! java -jar tools/rars1_6.jar nc me sm ae1 se1 "$1" < "${2:-/dev/null}" \
        > "$test_dir/actual" 2> "$test_dir/rars.log"; then
        cat "$test_dir/rars.log" >&2
        return 1
    fi
}

expect_error() {
    expected=$1
    shift
    if "$compiler" "$@" > "$test_dir/stdout" 2> "$test_dir/stderr"; then
        printf 'Expected failure for %s\n' "$*" >&2
        return 1
    fi
    if ! grep -F -- "$expected" "$test_dir/stderr" > /dev/null; then
        cat "$test_dir/stderr" >&2
        return 1
    fi
    test ! -s "$test_dir/stdout"
}

"$compiler" -O0 examples/first.cute -o "$test_dir/first.s"
grep -F 'mul t0, t0, t1' "$test_dir/first.s" > /dev/null
grep -F 'add t0, t0, t1' "$test_dir/first.s" > /dev/null
run_rars "$test_dir/first.s"
printf '14\n' | diff -u - "$test_dir/actual"

cp examples/first.cute "$test_dir/default.cute"
"$compiler" "$test_dir/default.cute"
diff -u "$test_dir/first.s" "$test_dir/default.s"

"$compiler" --tokens examples/first.cute > "$test_dir/actual"
printf '%s\n' LET 'IDENT(x)' EQ 'NUMBER(2)' PLUS 'NUMBER(3)' ASTERISK 'NUMBER(4)' NEWLINE \
    PRINT 'IDENT(x)' NEWLINE ENDOF | diff -u - "$test_dir/actual"
"$compiler" --ast examples/first.cute > "$test_dir/actual"
printf '%s\n' 'Let(x, Add(Integer(2), Multiply(Integer(3), Integer(4))))' \
    'Print(Variable(x))' | diff -u - "$test_dir/actual"
"$compiler" --ir -O0 examples/first.cute > "$test_dir/actual"
printf '%s\n' '%t0 = mul 3, 4' '%t1 = add 2, %t0' 'x = copy %t1' \
    'print_int x' | diff -u - "$test_dir/actual"

cat > "$test_dir/arithmetic.cute" <<'SOURCE'
PRINT 8 - 3 - 1
PRINT -7 / 2
PRINT 2147483647 + 1
PRINT 5 / 0
PRINT -2147483648 / -1
PRINT -2147483648
LET t0 = -2
LET main = t0
LET t0 = main * 3
PRINT -t0
SOURCE
"$compiler" "$test_dir/arithmetic.cute"
run_rars "$test_dir/arithmetic.s"
printf '%s\n' 4 -3 -2147483648 -1 -2147483648 -2147483648 6 | diff -u - "$test_dir/actual"

cat > "$test_dir/io.cute" <<'SOURCE'
PRINT "double"
INPUT n
PRINT n * 2
INPUT n
PRINT n
PRINT "café ☀ # 1234567890123456"
PRINT ""
SOURCE
"$compiler" "$test_dir/io.cute"
printf '7\n-4\n' > "$test_dir/input"
run_rars "$test_dir/io.s" "$test_dir/input"
printf 'double\n14\n-4\ncafé ☀ # 1234567890123456\n\n' | diff -u - "$test_dir/actual"

"$compiler" -O0 examples/demo.cute -o "$test_dir/demo.s"
printf '3\n' > "$test_dir/input"
run_rars "$test_dir/demo.s" "$test_dir/input"
printf 'six\n6\n' | diff -u - "$test_dir/actual"
printf '0\n' > "$test_dir/input"
run_rars "$test_dir/demo.s" "$test_dir/input"
printf '0\n' | diff -u - "$test_dir/actual"
"$compiler" --ast examples/demo.cute > "$test_dir/actual"
grep -F 'While(GT(Variable(n), Integer(0)))' "$test_dir/actual" > /dev/null
"$compiler" --ir examples/demo.cute > "$test_dir/actual"
grep -F 'branch_false n > 0,' "$test_dir/actual" > /dev/null
grep -F 'print_string "six"' "$test_dir/actual" > /dev/null

while read -r op true_left true_right false_left false_right; do
    printf 'IF %s %s %s THEN\nPRINT "%s"\nENDIF\n' "$true_left" "$op" "$true_right" "$op"
    printf 'IF %s %s %s THEN\nPRINT "unexpected"\nENDIF\n' "$false_left" "$op" "$false_right"
done > "$test_dir/comparisons.cute" <<'CASES'
== -1 -1 -1 0
!= -1 0 -1 -1
< -1 0 0 -1
<= -1 -1 0 -1
> 0 -1 -1 0
>= -1 -1 -1 0
CASES
"$compiler" "$test_dir/comparisons.cute"
run_rars "$test_dir/comparisons.s"
printf '%s\n' '==' '!=' '<' '<=' '>' '>=' | diff -u - "$test_dir/actual"

cat > "$test_dir/nested.cute" <<'SOURCE'
LET n = 3
IF n >= 3 THEN
    WHILE n + 0 > 0 REPEAT
        IF n <= 3 THEN
            PRINT n
        ENDIF
        LET n = n - 1
    ENDWHILE
ENDIF
SOURCE
"$compiler" "$test_dir/nested.cute"
run_rars "$test_dir/nested.s"
printf '3\n2\n1\n' | diff -u - "$test_dir/actual"

cat > "$test_dir/jumps.cute" <<'SOURCE'
LET counter = 2
LABEL counter
PRINT counter
LET counter = counter - 1
IF counter > 0 THEN
    GOTO counter
ENDIF
GOTO after
LET skipped = 9
LABEL after
PRINT skipped
IF 0 == 1 THEN
    INPUT introduced
ENDIF
PRINT introduced
SOURCE
"$compiler" "$test_dir/jumps.cute"
run_rars "$test_dir/jumps.s"
printf '2\n1\n0\n0\n' | diff -u - "$test_dir/actual"

awk 'BEGIN {
    print "IF 0 != 0 THEN"
    for (line = 0; line < 320; ++line) print "PRINT 1"
    print "ENDIF\nPRINT 42"
}' > "$test_dir/long-block.cute"
"$compiler" "$test_dir/long-block.cute"
run_rars "$test_dir/long-block.s"
printf '42\n' | diff -u - "$test_dir/actual"

printf 'IF 1 == 1 THEN\nPRINT 1\n' > "$test_dir/missing-end.cute"
expect_error "$test_dir/missing-end.cute:3:1: Expected 'ENDIF'" "$test_dir/missing-end.cute"
printf 'WHILE 1 < 2 REPEAT\nIF 1 != 0 THEN\nENDWHILE\n' > "$test_dir/wrong-end.cute"
expect_error "$test_dir/wrong-end.cute:3:1: Expected 'ENDIF'" "$test_dir/wrong-end.cute"
printf 'IF 1 < 2 < 3 THEN\nENDIF\n' > "$test_dir/comparison-chain.cute"
expect_error "Expected 'THEN' after the condition" "$test_dir/comparison-chain.cute"
printf 'PRINT "unterminated' > "$test_dir/string-error.cute"
expect_error 'Unterminated string literal' "$test_dir/string-error.cute"
printf 'LABEL loop\nIF 1 == 1 THEN\nLABEL loop\nENDIF\n' > "$test_dir/duplicate-label.cute"
expect_error "$test_dir/duplicate-label.cute:3:7: Duplicate label 'loop'" "$test_dir/duplicate-label.cute"
printf 'GOTO missing\n' > "$test_dir/missing-label.cute"
expect_error "$test_dir/missing-label.cute:1:6: Unknown label 'missing'" "$test_dir/missing-label.cute"

printf 'PRINT 1\r\n  !' > "$test_dir/lexical.cute"
expect_error "$test_dir/lexical.cute:2:3: Expected '=' after '!'" "$test_dir/lexical.cute"
test ! -e "$test_dir/lexical.s"
printf 'PRINT 1 +' > "$test_dir/syntax.cute"
"$compiler" --tokens "$test_dir/syntax.cute" > "$test_dir/actual"
grep -x PLUS "$test_dir/actual" > /dev/null
expect_error "$test_dir/syntax.cute:1:10: Expected an integer or identifier" --ast "$test_dir/syntax.cute"
printf 'PRINT missing\n' > "$test_dir/semantic.cute"
"$compiler" --ast "$test_dir/semantic.cute" > "$test_dir/actual"
printf '%s\n' 'Print(Variable(missing))' | diff -u - "$test_dir/actual"
expect_error "$test_dir/semantic.cute:1:7: Variable 'missing'" --ir "$test_dir/semantic.cute"
expect_error "Variable 'missing'" "$test_dir/semantic.cute" -o "$test_dir/default.s"
diff -u "$test_dir/first.s" "$test_dir/default.s"

expect_error 'Expected an output path after -o' examples/first.cute -o
expect_error 'Specify only one dump mode' --tokens --ast examples/first.cute
expect_error '-o requires assembly output mode' --ir -o "$test_dir/unused.s" examples/first.cute
expect_error 'Optimization level -O1 is not available yet' -O1 examples/first.cute
expect_error 'Cannot open source file' "$test_dir/missing.cute"
expect_error 'Assembly output would overwrite source file' "$test_dir/default.cute" -o "$test_dir/default.cute"
diff -u examples/first.cute "$test_dir/default.cute"
mkdir "$test_dir/output-directory"
expect_error 'rename' examples/first.cute -o "$test_dir/output-directory"
test -z "$(find "$test_dir" -name '.ttc-*' -print)"

: > "$test_dir/empty.cute"
"$compiler" "$test_dir/empty.cute"
run_rars "$test_dir/empty.s"
test ! -s "$test_dir/actual"

printf 'Compiler and RARS tests passed\n'
