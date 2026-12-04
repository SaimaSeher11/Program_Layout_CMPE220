/* ============================================================================
 *  test_fact_rec.c  —  checks the recursive factorial against docs/EXPECTED_LAYOUT.md
 *  Owner: Saima Ashraf
 * ----------------------------------------------------------------------------
 *  1. The assembler turns fact_rec into exactly these 16 words (worked out by
 *     hand from the encoding table in docs/isa/FINALIZED_ISA.md).
 *  2. At load, n = 5 is already in the data segment.
 *  3. Right after each of the 5 CALLs into fact, the stack holds exactly the
 *     return addresses and saved values listed in the expected-layout file.
 *  4. Right after each of the 5 RETs, R0 and SP match the unwind list.
 *  5. The 12-view summary (step / SP / R0 / R1 / result) matches
 *     docs/EXPECTED_LAYOUT.md.
 *  6. The result is 120, the stack is empty again, and the run took 49 steps.
 *
 *  Uses no library function except printf.   Run:  make test
 * ==========================================================================*/
#include <stdio.h>      /* printf only */

#include "assembler.h"
#include "cpu.h"
#include "programs.h"
#include "util.h"

static int passed = 0, failed = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (cond) passed++;                                                  \
        else { failed++; printf("  FAIL line %d: %s\n", __LINE__, #cond); }  \
    } while (0)

static CPU cpu;

/* The 16 instruction words, address 0x00..0x0F (encoded by hand). */
static const uint16_t TEXT[16] = {
    0x3140,   /* 0x00 main: LD   R1, [0x40]  */
    0xD004,   /* 0x01       CALL fact (0x04) */
    0x4041,   /* 0x02       ST   0x41, R0    */
    0x0000,   /* 0x03       HALT             */
    0x2201,   /* 0x04 fact: LDI  R2, 1       */
    0x1129,   /* 0x05       ALU  R1, R2, CMP */
    0xA00E,   /* 0x06       JZ   base (0x0E) */
    0xC00E,   /* 0x07       JN   base (0x0E) */
    0xF100,   /* 0x08       PUSH R1          */
    0x81FF,   /* 0x09       ADDI R1, -1      */
    0xD004,   /* 0x0A       CALL fact        */
    0xF101,   /* 0x0B       POP  R1          */
    0x1012,   /* 0x0C       ALU  R0, R1, MUL */
    0xE000,   /* 0x0D       RET              */
    0x2001,   /* 0x0E base: LDI  R0, 1       */
    0xE000    /* 0x0F       RET              */
};

/* Stack cells from the bottom (0xFE) upwards. The 5th call has all nine.
 * Return address 0x02 is main's; 0x0B is "after the recursive CALL".      */
static const uint16_t STACK[9] = {0x02, 5, 0x0B, 4, 0x0B, 3, 0x0B, 2, 0x0B};

/* 12-view summary from docs/EXPECTED_LAYOUT.md (step, SP, R1, R0, result). */
static const struct {
    long step;
    int sp;
    uint16_t r1, r0, result;
} SUMMARY[12] = {
    {  0, 0xFF, 0,   0,   0 },   /* 1 loaded              */
    {  2, 0xFE, 5,   0,   0 },   /* 2 call fact(5)        */
    {  9, 0xFC, 4,   0,   0 },   /* 3 call fact(4)        */
    { 16, 0xFA, 3,   0,   0 },   /* 4 call fact(3)        */
    { 23, 0xF8, 2,   0,   0 },   /* 5 call fact(2)        */
    { 30, 0xF6, 1,   0,   0 },   /* 6 call fact(1)        */
    { 35, 0xF7, 1,   1,   0 },   /* 7 ret fact(1)=1       */
    { 38, 0xF9, 2,   2,   0 },   /* 8 ret fact(2)=2       */
    { 41, 0xFB, 3,   6,   0 },   /* 9 ret fact(3)=6       */
    { 44, 0xFD, 4,  24,   0 },   /* 10 ret fact(4)=24     */
    { 47, 0xFF, 5, 120,   0 },   /* 11 ret fact(5)=120    */
    { 49, 0xFF, 5, 120, 120 },   /* 12 end (HALT)         */
};

int main(void) {
    /* 1. encoding + 2. data at load */
    CHECK(cpu_load(&cpu, program_source("fact_rec")) == 16);
    for (int a = 0; a < 16; a++) CHECK(cpu.ram[a] == TEXT[a]);
    CHECK(cpu.ram[0x40] == 5 && cpu.ram[0x41] == 0);
    CHECK(cpu.sp == 0xFF);

    /* labels left in the assembler's symbol table after load */
    {
        char lab[32];
        CHECK(asm_label_at(0x00, lab, (int)sizeof lab) == 1 && str_eq(lab, "main"));
        CHECK(asm_label_at(0x04, lab, (int)sizeof lab) == 1 && str_eq(lab, "fact"));
        CHECK(asm_label_at(0x0E, lab, (int)sizeof lab) == 1 && str_eq(lab, "base"));
        CHECK(asm_label_at(0x01, lab, (int)sizeof lab) == 0);
    }

    /* Snapshots for the 12-view summary (same moments as --layout). */
    struct { long step; int sp; uint16_t r1, r0, result; } snap[12];
    int nsnap = 0;
#define SNAP()                                                                   \
    do {                                                                         \
        snap[nsnap].step = cpu.steps;                                            \
        snap[nsnap].sp = cpu.sp;                                                 \
        snap[nsnap].r1 = cpu.r[1];                                               \
        snap[nsnap].r0 = cpu.r[0];                                               \
        snap[nsnap].result = cpu.ram[0x41];                                      \
        nsnap++;                                                                 \
    } while (0)

    SNAP();   /* view 1: loaded */

    /* 3. stack right after each CALL into fact; 4. R0/SP after each RET */
    StepInfo info;
    int calls = 0, rets = 0, muls = 0;
    const uint16_t want_r0[4] = {2, 6, 24, 120};   /* R0 after each MUL */
    const uint16_t ret_r0[5] = {1, 2, 6, 24, 120}; /* R0 after each RET  */
    const int      ret_sp[5] = {0xF7, 0xF9, 0xFB, 0xFD, 0xFF};
    while (!cpu.halted && cpu_step(&cpu, &info) == 0) {
        if (info.word == 0xD004) {                          /* CALL fact          */
            calls++;
            int cells = 2 * calls - 1;                      /* 1, 3, 5, 7, 9      */
            CHECK(cpu.pc == 0x04);
            CHECK(cpu.r[1] == (uint16_t)(6 - calls));       /* k = 5,4,3,2,1      */
            CHECK(cpu.sp == 0xFF - cells);
            for (int j = 0; j < cells; j++) CHECK(cpu.ram[0xFE - j] == STACK[j]);
            SNAP();                                         /* views 2-6          */
        }
        if (info.word == 0x1012 && muls < 4) CHECK(cpu.r[0] == want_r0[muls++]);
        if (info.word == 0xE000) {                          /* RET                */
            CHECK(rets < 5);
            CHECK(cpu.r[0] == ret_r0[rets]);
            CHECK(cpu.sp == ret_sp[rets]);
            rets++;
            SNAP();                                         /* views 7-11         */
        }
    }
    CHECK(calls == 5 && muls == 4 && rets == 5);

    /* 6. final state */
    CHECK(cpu.halted);
    CHECK(cpu.ram[0x41] == 120 && cpu.r[0] == 120);
    CHECK(cpu.ram[0x40] == 5);
    CHECK(cpu.sp == 0xFF);
    CHECK(cpu.steps == 49);
    SNAP();   /* view 12: end (HALT) */

    /* 5. summary table matches docs/EXPECTED_LAYOUT.md */
    CHECK(nsnap == 12);
    for (int i = 0; i < 12; i++) {
        CHECK(snap[i].step == SUMMARY[i].step);
        CHECK(snap[i].sp == SUMMARY[i].sp);
        CHECK(snap[i].r1 == SUMMARY[i].r1);
        CHECK(snap[i].r0 == SUMMARY[i].r0);
        CHECK(snap[i].result == SUMMARY[i].result);
        CHECK(SP_INIT - snap[i].sp == SP_INIT - SUMMARY[i].sp); /* stack items */
    }

    printf("fact_rec: %d checks passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
