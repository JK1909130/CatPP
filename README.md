# CatPP

catPiler (`catpp`) compiles the cat-themed `.nya` language to x86-64 Linux assembly (NASM), then assembles and links it.

```
catpp hello.nya   # builds ./hello (plus hello.asm and hello.o) in the current folder
./hello
```

The program is named after the source file and goes in the folder you run catpp from, so `catpp ../test.nya` from CLion's build folder makes `./test` there.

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

purr add(a, b) {             (=^.^=) functions: purr name(params) { }
    wetuwn a + b;
}
pwint(add(2, 3));

exit(0);
```

| Feature | Syntax |
| --- | --- |
| Declare / assign | `meow x = expr;` / `x = expr;` |
| If / else | `meoif (cond) { } meolse meoif (cond) { } meolse { }` |
| While | `miaw (cond) { }` |
| For | `fur (meow i = 0; i < 10; i = i + 1) { }` |
| Print | `pwint(expr);` or `pwint("text");` (escapes: `\"` and `\\`) |
| Function | `purr name(a, b) { wetuwn a + b; }`, called as `name(1, 2)` in an expression or as `name(1, 2);` on its own |
| Return | `wetuwn expr;` or `wetuwn;` (gives 0) |
| Exit | `exit(expr);` (exit code; programs exit with 0 by default) |
| Comment | `(=^.^=)` to the end of the line |
| Operators | `* /`, then `+ -`, then `< > <= >=`, then `== !=`, then `&&`, then `\|\|` (C precedence); unary `!` and `-` |

Like C, any non-zero number counts as true, comparisons and `&& || !` give `1` or `0`, and `&&`/`||` skip the right side when the left side already decides the result. Division rounds toward zero, and dividing by zero crashes the program like in C. Expressions are evaluated left to right, including function arguments. Numbers must fit in a signed 64-bit integer. Variables declared inside `{ }` only exist inside that block, and an inner block may reuse an outer variable's name.

Functions take and return 64-bit integers. They can be defined anywhere at the top level (before or after they're called), can call each other and themselves recursively, and only see their own parameters and local variables, not the main program's. A function that ends without `wetuwn` returns 0. `wetuwn` in the main program ends the program with that exit code, like `return` in C's `main`.

Every `pwint` prints a smug cat with the text beside its mouth. The cat was converted from a photo with `tools/photo_to_ascii.py`.

```
                                           \____/
                                       \\\:::---:|
                                    \\...:::::..:
  _//                          ____. ...:----:..|
      //__________________.:.:::     ..:::::::.:|
                                      .....   =%|
                               /---\\     .  :%%|
                              /      \_      *%%|
                           _//         -     -%%%
  =*+=.                      .-=+****=:/      *%%|
 -%%%%%#*+-:.               -%%%%*%%%%#=        #|
 .*%%%%%%%%%-               +%%%%%%%%*=          |
 / :=+**+=--                :=--===:. \

                                                  |
                                        ..       :|
..           .---:----=++=.         ..:-+=::     :%
-.           /-#%#*#*%@#+.             =+---:..  :%|
..              :*%@@#-               =*--:::.   +%%
...            .:-+#*-::..  .   ....-**-:.:.     *%%|
  ..:.:::--=--==+*#%%#*+====+====+*##+-..         .*%|
   ..-==+*###%%%%@%%%%%%%%%%%%%%%%#*=-::..         /-|   hello
::----=++**###%%#################*+=--:.             /|
```

## Tests

```
tests/run_tests.sh                       # builds catpp with g++ and runs every test
tests/run_tests.sh cmake-build-debug-wsl/catpp   # or test an existing build
```

Each `tests/*.nya` starts with `(=^.^=) expect: N` (expected exit code) or `(=^.^=) expect-error: TEXT` (catpp must reject it). A matching `tests/NAME.out` file, if present, is compared to the program's output. Needs `nasm` and `ld`.
