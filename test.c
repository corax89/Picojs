/*
 * PicoJS — standalone test on PC (Linux / macOS / Windows)
 *
 * Compile:
 *   gcc -Wall -o test test.c -lm
 *
 * Run:
 *   ./test
 */

#define PICOJS_IMPLEMENTATION
#include "picojs.h"

#include <stdio.h>
#include <string.h>

/* ----- native functions ----- */

picojs_val native_print(int argc, picojs_val *argv) {
    for (int i = 0; i < argc; i++) {
        if (i) putchar(' ');
        fputs(picojs_to_str(argv[i]), stdout);
    }
    putchar('\n');
    return picojs_undef();
}

picojs_val native_add(int argc, picojs_val *argv) {
    if (argc < 2) return picojs_num(0);
    return picojs_num(picojs_to_num(argv[0]) + picojs_to_num(argv[1]));
}

/* helper: run code and print result or error */
static void run(const char *code) {
    printf("> %s\n", code);
    if (picojs_exec_safe(code) != 0) {
        printf("Error: %s\n", picojs_last_error());
    } else {
        picojs_val r = picojs_last_result();
        if (picojs_is_num(r) || picojs_is_str(r))
            printf("= %s\n", picojs_to_str(r));
    }
    picojs_cleanup();
}

int main(void) {
    picojs_init();
    picojs_register("print", native_print);
    picojs_register("add",   native_add);

    printf("PicoJS v1.0 // PC test\n\n");

    /* arithmetic */
    run("2 + 3 * 4");
    run("(1 + 2) * 3");

    /* strings */
    run("\"hello\" + \" \" + \"world\"");

    /* variables */
    run("var x = 42");
    run("x * 2");
    run("var s = \"ok\"");

    /* arrays */
    run("var a = [10, 20, 30]");
    run("a[0] + a[2]");
    run("a.length");

    /* objects */
    run("var o = {name: \"test\", val: 7}");
    run("o.val * 2");

    /* functions */
    run("function square(n) { return n * n; }");
    run("square(9)");

    /* fibonacci */
    run("function fib(n) { if (n < 2) return n; return fib(n-1) + fib(n-2); }");
    run("fib(10)");

    /* loops */
    run("var sum = 0; var i = 0; while (i < 5) { sum = sum + i; i = i + 1; } sum");

    /* bitwise */
    run("0xFF & 0x0F");
    run("1 << 4");
    run("0xFF ^ 0xAA");

    /* if/else */
    run("var r = 0; if (1 > 2) r = 1; else r = 2; r");

    /* native function */
    run("add(3, 4)");

    /* closures */
    run("function mkadd(n) { return function(x) { return x + n; }; }");
    run("var add5 = mkadd(5)");
    run("add5(10)");

    /* print via native */
    run("print(\"result:\", 42)");

    printf("\nDone.\n");
    return 0;
}
