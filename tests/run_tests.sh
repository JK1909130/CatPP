#!/usr/bin/env bash
# Runs every tests/*.nya through catpp, assembles + runs it, and checks:
#   (=^.^=) expect: N              -> program must exit with code N
#   (=^.^=) expect-error: TEXT     -> catpp itself must fail and print TEXT
#   tests/NAME.out (if it exists)  -> program's stdout must match it exactly
#
# usage: tests/run_tests.sh [path/to/catpp]   (builds one with g++ if omitted)

cd "$(dirname "$0")" || exit 1
TESTS_DIR="$(pwd)"

if [ -n "$1" ]; then
    CATPP="$(realpath "$1")"
else
    CATPP="$(mktemp -d)/catpp"
    g++ -std=c++20 -o "$CATPP" ../src/main.cpp || { echo "build failed"; exit 1; }
fi

pass=0
fail=0
for test in "$TESTS_DIR"/*.nya; do
    name="$(basename "$test" .nya)"
    work="$(mktemp -d)"
    cp "$test" "$work/prog.nya"
    header="$(head -n 1 "$test" | tr -d '\r')"   # tolerate Windows line endings

    if [[ "$header" == *"expect-error:"* ]]; then
        want="${header#*expect-error: }"
        err="$(cd "$work" && "$CATPP" prog.nya 2>&1)"
        if [ $? -ne 0 ] && [[ "$err" == *"$want"* ]]; then
            echo "PASS  $name"; pass=$((pass + 1))
        else
            echo "FAIL  $name: expected a compile error containing '$want', got: $err"; fail=$((fail + 1))
        fi
    else
        want="${header#*expect: }"
        if ! (cd "$work" && "$CATPP" prog.nya > build.log 2>&1 && [ -x prog ]); then
            echo "FAIL  $name: did not compile"; cat "$work/build.log"; fail=$((fail + 1)); continue
        fi
        (cd "$work" && ./prog > stdout.txt)
        got=$?
        ok=1
        [ "$got" != "$want" ] && { echo "FAIL  $name: exit code $got, expected $want"; ok=0; }
        if [ -f "$TESTS_DIR/$name.out" ] && ! diff -q "$TESTS_DIR/$name.out" "$work/stdout.txt" > /dev/null; then
            echo "FAIL  $name: stdout differs:"; diff "$TESTS_DIR/$name.out" "$work/stdout.txt"; ok=0
        fi
        if [ $ok -eq 1 ]; then echo "PASS  $name"; pass=$((pass + 1)); else fail=$((fail + 1)); fi
    fi
    rm -rf "$work"
done

echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
