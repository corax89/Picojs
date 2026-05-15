/*
 * PicoJS on Arduino Uno — REPL via Serial
 *
 * Requirements:
 *   - picojs.h in the same folder (or in libraries/)
 *   - Arduino Uno (ATmega328P, 2 KB RAM, 32 KB flash)
 *
 * Commands (9600 baud):
 *   > 2+3                   — auto-prints result: 5
 *   > mem()                 — auto-prints free RAM: 1384
 *   > print("hello")        — prints "hello" (no auto-print)
 *   > var x = 10            — declares variable (no auto-print)
 *   > function f(n){        — multi-line input (balanced braces)
 *   ...    return n*2;
 *   ... }
 *   > print(f(5))           — prints 10
 *
 * Native functions:
 *   print(...)  — output to Serial (with newline)
 *   millis()    — Arduino millis()
 *   delay(ms)   — Arduino delay()
 *   pin(p, m)   — pinMode(p, m)
 *   digw(p, v)  — digitalWrite(p, v)
 *   digr(p)     — digitalRead(p)
 *   anr(p)      — analogRead(p)
 *   mem()       — free RAM in bytes
 *   gc()        — force garbage collection
 */

#include <Arduino.h>

#define PICOJS_IMPLEMENTATION
#include "picojs.h"

/* ===== Free RAM helper (standalone C, no JS needed) ===== */

static int freeRam(void) {
    extern int __heap_start;
    extern char *__brkval;
    int top;
    int v = (int)&top;
    return __brkval ? v - (int)__brkval : v - (int)&__heap_start;
}

/* ===== Native functions for Arduino ===== */

picojs_val native_print(int argc, picojs_val *argv) {
    for (int i = 0; i < argc; i++) {
        if (i) Serial.print(' ');
        Serial.print(picojs_to_str(argv[i]));
    }
    Serial.println();
    return picojs_undef();
}

picojs_val native_millis(int argc, picojs_val *argv) {
    (void)argc; (void)argv;
    return picojs_num((double)millis());
}

picojs_val native_delay(int argc, picojs_val *argv) {
    if (argc > 0) ::delay((unsigned long)picojs_to_num(argv[0]));
    return picojs_undef();
}

picojs_val native_pin(int argc, picojs_val *argv) {
    if (argc >= 2)
        pinMode((int)picojs_to_num(argv[0]), (int)picojs_to_num(argv[1]));
    return picojs_undef();
}

picojs_val native_digw(int argc, picojs_val *argv) {
    if (argc >= 2)
        digitalWrite((int)picojs_to_num(argv[0]), (int)picojs_to_num(argv[1]));
    return picojs_undef();
}

picojs_val native_digr(int argc, picojs_val *argv) {
    if (argc > 0) return picojs_num(digitalRead((int)picojs_to_num(argv[0])));
    return picojs_num(0);
}

picojs_val native_anr(int argc, picojs_val *argv) {
    if (argc > 0) return picojs_num(analogRead((int)picojs_to_num(argv[0])));
    return picojs_num(0);
}

picojs_val native_mem(int argc, picojs_val *argv) {
    (void)argc; (void)argv;
    return picojs_num((double)freeRam());
}

picojs_val native_gc(int argc, picojs_val *argv) {
    (void)argc; (void)argv;
    picojs_cleanup();
    return picojs_undef();
}

/* ===== Input buffer ===== */

/*
 * Compact buffer sizes to save SRAM on ATmega328P (2 KB total).
 * LINE_BUF:     64 bytes  — enough for one line of JS
 * MULTILINE_BUF: 64 bytes  — enough for a small multi-line snippet
 * Total: 128 bytes (6.25% of RAM, down from 256 in original)
 */
#define LINE_BUF 64
#define MULTILINE_BUF 64

char lineBuf[LINE_BUF];
int linePos = 0;

char execBuf[MULTILINE_BUF];
int execPos = 0;

/*
 * CRLF handling: Serial Monitor (Windows) sends \r\n.
 * skipLF prevents double-processing.
 */
static bool skipLF = false;

/* Check balanced braces / parens / brackets */
int braceDepth(const char *s) {
    int d = 0, inStr = 0;
    char sq = 0;
    for (const char *p = s; *p; p++) {
        if (inStr) {
            if (*p == '\\') { p++; continue; }
            if (*p == sq) inStr = 0;
            continue;
        }
        if (*p == '"' || *p == '\'') { sq = *p; inStr = 1; continue; }
        if (*p == '{' || *p == '(' || *p == '[') d++;
        if (*p == '}' || *p == ')' || *p == ']') d--;
    }
    return d;
}

/*
 * Execute accumulated buffer.
 *
 * Uses picojs_exec_safe() for error recovery — on any JS error
 * (syntax, runtime, not callable, etc.) the Arduino continues
 * running instead of resetting via exit(1).
 *
 * After successful execution, auto-prints the last expression result
 * if it is a number or string (like Node.js REPL).
 * On error, prints the error message to Serial.
 *
 * Always ensures a trailing newline before the next prompt,
 * so "> " never sticks to the end of previous output.
 */
void execBuffer(void) {
    if (execPos == 0) return;
    execBuf[execPos] = '\0';

    /*
     * Pre-flight memory check.
     *
     * Parsing + evaluation needs at least ~200 bytes of contiguous heap
     * (tokenizer strings, AST nodes, GC nodes, scope/eval temps).
     * If we start parsing with less, malloc() fails silently on AVR
     * (NULL dereference writes to register space at addr 0 instead of
     * crashing), corrupting parser state and producing misleading
     * errors like "bad token".
     *
     * We check early and give a clear "out of memory" message so the
     * user can run gc() or reassign variables to free RAM.
     */
    if (freeRam() < 200) {
        Serial.print(F("Error: out of memory ("));
        Serial.print(freeRam());
        Serial.println(F("b free, need 200b)"));
        execPos = 0;
        return;
    }

    if (picojs_exec_safe(execBuf) != 0) {
        /* Error — print message, keep running */
        Serial.print(F("Error: "));
        Serial.println(picojs_last_error());
    } else {
        /* Auto-print last result if it is a number or string.
         * Leading newline is already provided by Enter-echo in loop(). */
        picojs_val r = picojs_last_result();
        if (picojs_is_num(r) || picojs_is_str(r)) {
            Serial.println(picojs_to_str(r));
        }
        /* For undefined/object results (print(), var, etc.)
         * no extra output needed — print() already wrote to Serial,
         * and var/object declarations don't need auto-print. */
    }

    /* Reclaim memory immediately */
    picojs_cleanup();
    execPos = 0;
}

/* ===== Setup / Loop ===== */

void setup() {
    Serial.begin(9600);
    while (!Serial && millis() < 3000);

    int ramBefore = freeRam();

    picojs_init();
    picojs_register("print",  native_print);
    picojs_register("millis", native_millis);
    picojs_register("delay",  native_delay);
    picojs_register("pin",    native_pin);
    picojs_register("digw",   native_digw);
    picojs_register("digr",   native_digr);
    picojs_register("anr",    native_anr);
    picojs_register("mem",    native_mem);
    picojs_register("gc",     native_gc);

    int ramAfter = freeRam();

    Serial.println(F("PicoJS v1.0 // Arduino Uno"));
    Serial.print(F("RAM free: "));
    Serial.print(ramAfter);
    Serial.print(F(" bytes (init used "));
    Serial.print(ramBefore - ramAfter);
    Serial.println(F(")"));
    Serial.println(F("Type JS code. Empty line = execute."));
    Serial.print(F("> "));
}

void loop() {
    while (Serial.available() > 0) {
        int c = Serial.read();

        /* Skip \n that follows \r (CRLF from Windows Serial Monitor) */
        if (skipLF) {
            skipLF = false;
            if (c == '\n') continue;
        }

        if (c == '\n' || c == '\r') {
            /* Remember \r so we can skip a following \n */
            if (c == '\r') skipLF = true;

            if (linePos > 0) {
                Serial.println(); /* echo newline before execution output */
                lineBuf[linePos] = '\0';

                /* Append current line to execution buffer */
                if (execPos > 0 && execPos < MULTILINE_BUF - 2)
                    execBuf[execPos++] = '\n';
                int len = (int)strlen(lineBuf);
                if (execPos + len < MULTILINE_BUF - 1) {
                    memcpy(execBuf + execPos, lineBuf, len);
                    execPos += len;
                } else {
                    Serial.println(F("[buffer overflow]"));
                    execPos = 0;
                }

                int depth = braceDepth(execBuf);
                if (depth <= 0) {
                    execBuffer();
                    Serial.print(F("> "));
                } else {
                    Serial.print(F("... "));
                }
                linePos = 0;
            } else {
                /* Empty Enter: execute pending multi-line code,
                 * or just show prompt if nothing is pending */
                if (execPos > 0) {
                    Serial.println();
                    execBuffer();
                    Serial.print(F("> "));
                } else {
                    Serial.print(F("> "));
                }
            }

        } else if (c == 8 || c == 127) {
            /* Backspace / Delete */
            if (linePos > 0) {
                linePos--;
                Serial.print(F("\b \b"));
            }

        } else if (c >= 32 && linePos < LINE_BUF - 1) {
            /* Printable character — echo and buffer */
            lineBuf[linePos++] = (char)c;
            Serial.print((char)c);
        }
    }
}
