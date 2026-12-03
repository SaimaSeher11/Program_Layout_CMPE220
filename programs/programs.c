/* ============================================================================
 *  programs.c  —  the recursive program, stored as assembly text
 * ----------------------------------------------------------------------------
 *  The course allows no library functions except printing, so the simulator
 *  cannot open .asm files. Each program is kept here as a C string instead and
 *  handed to the assembler. The text is identical to programs/fact_rec.asm, which is kept
 *  beside it for easy reading: if you change one, change the other.
 *
 *  To add a program: write its string below and add a line to PROGRAMS[].
 * ==========================================================================*/
#include "programs.h"
#include "util.h"

/* ---- recursive factorial fact(5), Dec 5 assignment (programs/fact_rec.asm) ---*/
static const char FACT_REC_SOURCE[] =
    "; ===========================================================================\n"
    ";  fact_rec.asm  —  recursive factorial, hand-translated from fact_rec.c\n"
    ";\n"
    ";  C source (fact_rec.c):\n"
    ";      int n = 5;   int result;\n"
    ";      int fact(int k){ if (k <= 1) return 1; return k * fact(k - 1); }\n"
    ";      int main(void){ result = fact(n); return 0; }\n"
    ";\n"
    ";  Calling convention:\n"
    ";      argument k  -> R1          return value -> R0\n"
    ";      CALL pushes the return address on the stack\n"
    ";      fact PUSHes k before recursing and POPs it back before it multiplies\n"
    ";  Registers: R0 = return value, R1 = k, R2 = constant 1\n"
    ";  Memory:    n = RAM[0x40] (starts at 5), result = RAM[0x41]\n"
    "; ===========================================================================\n"
    "        .equ n,      0x40\n"
    "        .equ result, 0x41\n"
    "        .word n, 5          ; global n starts as 5 in the DATA segment\n"
    "\n"
    "main:   LD   R1, [n]        ; k = n                      (argument in R1)\n"
    "        CALL fact           ; R0 = fact(k)               (pushes return address)\n"
    "        ST   [result], R0   ; result = R0\n"
    "        HALT                ; stop\n"
    "\n"
    "fact:   LDI  R2, 1          ; R2 = 1\n"
    "        ALU  R1, R2, CMP    ; compare k with 1  (Z if k == 1, N if k < 1)\n"
    "        JZ   base           ; k == 1  -> base case\n"
    "        JN   base           ; k <  1  -> base case\n"
    "        PUSH R1             ; save k on the stack\n"
    "        ADDI R1, -1         ; k = k - 1\n"
    "        CALL fact           ; R0 = fact(k - 1)           (recursive call)\n"
    "        POP  R1             ; get the saved k back\n"
    "        ALU  R0, R1, MUL    ; R0 = fact(k - 1) * k\n"
    "        RET                 ; return R0 to the caller\n"
    "\n"
    "base:   LDI  R0, 1          ; return value = 1\n"
    "        RET                 ; return to the caller\n"
    ;

static const struct { const char *name; const char *source; } PROGRAMS[] = {
    {"fact_rec", FACT_REC_SOURCE},
};
#define NPROGRAMS ((int)(sizeof PROGRAMS / sizeof PROGRAMS[0]))

int program_count(void) { return NPROGRAMS; }

const char *program_name(int i) { return PROGRAMS[i].name; }

const char *program_source(const char *name) {
    for (int i = 0; i < NPROGRAMS; i++)
        if (str_eq(PROGRAMS[i].name, name)) return PROGRAMS[i].source;
    return 0;                                   /* no such program */
}
