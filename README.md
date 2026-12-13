# CatPP

catPiler (`catpp`) compiles the cat-themed `.nya` language to x86-64 Linux assembly (NASM), then assembles and links it.

```
catpp <filename.nya>   # writes out.asm, out.o and the executable ./out
```

## The language

```
(=^.^=) comments start with a cat face and run to the end of the line

meow x = 10;                 (=^.^=) declare a variable (64-bit signed integer)
x = x * 2 + (3 - 1) / 2;     (=^.^=) reassign; + - * / and parentheses, -x for negatives

meoif (x > 15 && !(x == 30)) {
    pwint("big");
} meolse meoif (x == 30) {
    pwint("thirty");
} meolse {
    pwint("small");
}

meow n = 3;
miaw (n > 0) {               (=^.^=) while
    n = n - 1;
}

fur (meow i = 0; i < 5; i = i + 1) {   (=^.^=) for: init; condition; step (any part may be empty)
    pwint(i);
}

exit(0);
```

| Feature | Syntax |
| --- | --- |
| Declare / assign | `meow x = expr;` / `x = expr;` |
| If / else | `meoif (cond) { } meolse meoif (cond) { } meolse { }` |
| While | `miaw (cond) { }` |
| For | `fur (meow i = 0; i < 10; i = i + 1) { }` |
| Print | `pwint(expr);` or `pwint("text");` (escapes: `\"` and `\\`) |
| Exit | `exit(expr);` (exit code; programs exit with 0 by default) |
| Comment | `(=^.^=)` to the end of the line |
| Operators | `* /`, then `+ -`, then `< > <= >=`, then `== !=`, then `&&`, then `\|\|` (C precedence); unary `!` and `-` |

Like C, any non-zero number counts as true, comparisons and `&& || !` give `1` or `0`, and `&&`/`||` skip the right side when the left side already decides the result. Division rounds toward zero. Variables declared inside `{ }` only exist inside that block, and an inner block may reuse an outer variable's name.

Every `pwint` prints its output in a cat's speech bubble:

```
 _______
< hello >
 -------
   \
    \   /\_/\
       ( o.o )
        > ^ <
```

## Tests

```
tests/run_tests.sh                       # builds catpp with g++ and runs every test
tests/run_tests.sh cmake-build-debug-wsl/catpp   # or test an existing build
```

Each `tests/*.nya` starts with `(=^.^=) expect: N` (expected exit code) or `(=^.^=) expect-error: TEXT` (catpp must reject it). A matching `tests/NAME.out` file, if present, is compared to the program's output. Needs `nasm` and `ld`.
