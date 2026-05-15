# PicoJS v1.0

A header-only, miniature JavaScript interpreter designed for **Arduino Uno** (ATmega328P: 2 KB SRAM, 32 KB flash). PicoJS is also fully portable and compiles on any standard C platform (Linux, macOS, Windows).

## Features

### Supported JavaScript Subset

| Category              | Features                                              |
|-----------------------|-------------------------------------------------------|
| **Types**             | Number, String, Boolean, Object, Array, null, undefined |
| **Variables**         | `var`, `let`, `const` declarations                     |
| **Operators**         | `+`, `-`, `*`, `/`, `%`, `=`, `==`, `!=`, `<`, `>`, `<=`, `>=`, `&&`, `\|\|`, `!`, `++`, `--`, `~` |
| **Bitwise**           | `&`, `\|`, `^`, `<<`, `>>`, `>>>`                     |
| **String concat**     | `"hello" + " " + "world"`                             |
| **Type coercion**     | `"x" + 1` → `"x1"`, `1 * "2"` → `2`, `+"5"` → `5`  |
| **Ternary**           | `cond ? a : b`                                        |
| **Control flow**      | `if`/`else`, `while`, `for`, `return`, `break`        |
| **Functions**         | Named and anonymous, closures, recursion, `this`       |
| **Objects**           | `{ key: value }`, property access (`obj.x`), assignment |
| **Arrays**            | `[1, 2, 3]`, index access (`a[0]`), `.length`        |
| **Comments**          | `//` single-line, `/* */` multi-line                  |
| **Hex numbers**       | `0xFF`, `0xDEAD`                                     |
| **Garbage collection**| Mark-sweep GC with root registration, manual `gc()`   |
| **Error recovery**    | `picojs_exec_safe()` + `setjmp` — no hard crashes     |

### What is NOT Supported (intentionally, to save flash/RAM)

- `class` / `new` / `this` in constructors
- `typeof` operator
- `switch` statement
- Template literals, destructuring, spread operator
- Built-in objects (`Math`, `String`, `Array`, `JSON`, etc.)
- Exception handling (`try`/`catch`/`throw`)

## Files

| File           | Description                                         |
|----------------|-----------------------------------------------------|
| `picojs.h`     | Header-only interpreter engine (~940 lines)          |
| `jstest.ino`   | Arduino Uno sketch — REPL via Serial (9600 baud)    |
| `jstest_pc.c`  | PC example — REPL via stdin/stdout                  |
| `README.md`    | This file                                           |

## Quick Start

### Arduino Uno

1. Place `picojs.h` in the same folder as the sketch (or in `libraries/`).
2. Open `jstest.ino` in the Arduino IDE.
3. Select **Board: Arduino Uno**, connect via USB.
4. Upload. Open Serial Monitor at **9600 baud**.
5. Type JavaScript and press Enter.

### PC (Linux / macOS / Windows)

```bash
# Compile
gcc -o picojs jstest_pc.c -lm

# Run
./picojs
```

Type JavaScript expressions, press Enter to evaluate.
Press Enter on an empty line to execute multi-line code.
Type `quit()` or press Ctrl-D to exit.

### Embedding in Your Own C Program

```c
#include "picojs.h"

int main(void) {
    picojs_init();

    // Register a native function
    picojs_register("multiply", native_multiply);

    // Execute JavaScript
    picojs_exec("var x = multiply(6, 7);");

    // Get last result
    picojs_val result = picojs_last_result();
    printf("Result: %s\n", picojs_to_str(result));

    // Clean up (run garbage collector)
    picojs_cleanup();
    return 0;
}
```

## API Reference

### Initialization / Execution

| Function                     | Description                                         |
|------------------------------|-----------------------------------------------------|
| `picojs_init()`              | Create global scope, reset state                    |
| `picojs_exec(code)`          | Execute JS code string. Returns 0 on success.       |
| `picojs_exec_safe(code)`     | Execute with error recovery (longjmp). Returns 0 on success, -1 on error. |
| `picojs_last_error()`        | Returns last error message string (after `exec_safe`) |
| `picojs_last_result()`       | Returns last expression result value                 |
| `picojs_register(name, fn)`  | Register a native C function in the global scope    |
| `picojs_cleanup()`           | Run garbage collector, free unreferenced memory     |

### Value Helpers

| Function                     | Description                                         |
|------------------------------|-----------------------------------------------------|
| `picojs_num(double)`         | Create a number value                               |
| `picojs_str(const char *)`   | Create a string value (copies the string)           |
| `picojs_bool(int)`           | Create a boolean value                              |
| `picojs_null()`              | Create a null value                                 |
| `picojs_undef()`             | Create an undefined value                           |
| `picojs_to_num(val)`         | Convert value to double (NaN → 0)                  |
| `picojs_to_str(val)`         | Convert value to string representation              |
| `picojs_is_num/str/bool/obj/null/undef(val)` | Type checks                             |

### Native Function Signature

```c
typedef picojs_val (*picojs_native_fn)(int argc, picojs_val *argv);

picojs_val native_add(int argc, picojs_val *argv) {
    if (argc < 2) return picojs_num(0);
    return picojs_num(picojs_to_num(argv[0]) + picojs_to_num(argv[1]));
}
```

## Arduino Native Functions

| Function        | Description                                    |
|-----------------|------------------------------------------------|
| `print(...)`    | Print values to Serial (with newline)          |
| `millis()`      | Arduino `millis()` — uptime in milliseconds    |
| `delay(ms)`     | Arduino `delay()`                              |
| `pin(p, m)`     | `pinMode(p, m)`                                |
| `digw(p, v)`    | `digitalWrite(p, v)`                           |
| `digr(p)`       | `digitalRead(p)` → number                      |
| `anr(p)`        | `analogRead(p)` → number                       |
| `gc()`          | Force garbage collection                       |

## Memory Consumption

### Arduino Uno (ATmega328P)

| Metric                        | Value           |
|-------------------------------|-----------------|
| Total SRAM                    | 2048 bytes      |
| Free RAM after `picojs_init()` + native functions | ~950 bytes |
| Init overhead (picojs + 8 natives) | ~500 bytes    |
| Input buffers (line + exec)   | 128 bytes       |
| Global interpreter state      | ~50 bytes       |
| Error buffer                  | 24 bytes        |

### Per-Operation Heap Usage (approximate)

| Operation                        | Heap used    |
|----------------------------------|--------------|
| `2 + 3`                          | ~30 bytes    |
| `var x = 10`                     | ~50 bytes    |
| `var s = "hello"`                | ~40 bytes    |
| `function f(a,b){ return a+b; }` | ~90 bytes    |
| `[1, 2, 3]`                      | ~60 bytes    |
| `{ x: 1, y: 2 }`                 | ~70 bytes    |
| `var a = ["one","two","three"]`  | ~100 bytes   |

### Flash (Program Memory)

| Component                  | Approximate size |
|----------------------------|------------------|
| `picojs.h` engine          | ~10-12 KB        |
| Arduino sketch (`jstest.ino`) | ~1-2 KB       |
| Total compiled binary      | ~12-14 KB of 32 KB available |

### Optimization Techniques

- **PROGMEM strings**: Error messages and keyword tables stored in flash, not RAM
- **No printf**: Uses `dtostrf`/`ltoa` on AVR instead of `sprintf("%.15g",...)`, saving ~1.5 KB flash
- **Compact GC node**: 6 bytes per tracked allocation (was 8 with padding)
- **Pre-allocated scope arrays**: 8 slots on first registration to avoid per-variable `realloc`
- **20+ OOM checks**: NULL return from `malloc` is caught early with a clear "out of memory" message
- **Pre-flight memory check**: `execBuffer()` refuses to parse if free RAM < 200 bytes

## Usage Examples

```javascript
// Arithmetic
> 2 + 3 * 4
14

// Variables
> var x = 10
> x * x
100

// Strings
> "hello" + " " + "world"
hello world

// Arrays
> var a = [10, 20, 30]
> a[1]
20

// Functions with closures
> function add(a, b) { return a + b; }
> add(3, 4)
7

// Objects
> var obj = { name: "PicoJS", version: 1 }
> obj.name
PicoJS

// Loops
> var sum = 0; for (var i = 1; i <= 5; i++) sum += i; sum
15

// Bitwise operations
> 0xFF & 0x0F
15
> 1 << 8
256

// Arduino hardware (on Arduino only)
> pin(13, 1)
> digw(13, 1)
> delay(1000)
> digw(13, 0)

// Garbage collection
> gc()
```