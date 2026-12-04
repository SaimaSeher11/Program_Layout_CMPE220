/* ============================================================================
 *  dump.c  —  memory / register printouts for the CPU simulator (see dump.h)
 *  Owners: Anupama Singh, Geeshitha Mamidi
 * ----------------------------------------------------------------------------
 *  Every RAM row shows one 16-bit word four ways:
 *    Hex | Binary | ASCII (high byte, low byte) | Contents (instruction/value)
 *  Only printf is used; all other text is built with our own helpers (util.c).
 * ==========================================================================*/
#include <stdio.h>      /* printf only: prints the memory and registers */

#include "assembler.h"
#include "dump.h"
#include "util.h"

#define LINE "=============================================================================="
#define THIN "------------------------------------------------------------------------------"

/* Names of the ALU function codes 0..9 (index = fn field of an ALU word). */
static const char *ALU_NAME[] = {"ADD", "SUB", "MUL", "DIV", "AND",
                                 "OR",  "NOT", "SHL", "SHR", "CMP"};

/* Append "R<n>" (a register name) to the text buffer. */
static void put_reg(Text *t, unsigned n) {
    text_str(t, "R");
    text_dec(t, n);
}

/* Turn one 16-bit instruction word back into assembly text.
 * Fields: op = bits 15-12, rd = 11-8, rs = 7-4, fn = 3-0, imm = 7-0. */
void disassemble(uint16_t w, char *out, int size) {
    unsigned op = (w >> 12) & 0xF, rd = (w >> 8) & 0xF, rs = (w >> 4) & 0xF;
    unsigned fn = w & 0xF, imm = w & 0xFF;
    int simm = (imm & 0x80) ? (int)imm - 0x100 : (int)imm;
    Text t;
    text_init(&t, out, size);

    switch (op) {
    case OP_HALT: text_str(&t, "HALT"); break;
    case OP_ALU:
        text_str(&t, "ALU ");  put_reg(&t, rd);  text_str(&t, ", ");  put_reg(&t, rs);
        text_str(&t, ", ");
        if (fn <= FN_CMP) { text_str(&t, ALU_NAME[fn]); }
        else { text_str(&t, "??? (fn "); text_dec(&t, fn); text_str(&t, ")"); }
        break;
    case OP_LDI:  text_str(&t, "LDI ");  put_reg(&t, rd);  text_str(&t, ", ");  text_dec(&t, imm); break;
    case OP_LD:   text_str(&t, "LD ");   put_reg(&t, rd);  text_str(&t, ", [0x"); text_hex(&t, imm, 2); text_str(&t, "]"); break;
    case OP_ST:   text_str(&t, "ST 0x"); text_hex(&t, imm, 2); text_str(&t, ", "); put_reg(&t, rd); break;
    case OP_LDR:  text_str(&t, "LDR ");  put_reg(&t, rd);  text_str(&t, ", [");  put_reg(&t, rs);
                  text_str(&t, "+");     text_dec(&t, fn); text_str(&t, "]"); break;
    case OP_STR:  text_str(&t, "STR ["); put_reg(&t, rs);  text_str(&t, "+");    text_dec(&t, fn);
                  text_str(&t, "], ");   put_reg(&t, rd); break;
    case OP_MOV:  text_str(&t, "MOV ");  put_reg(&t, rd);  text_str(&t, ", ");  put_reg(&t, rs); break;
    case OP_ADDI: text_str(&t, "ADDI "); put_reg(&t, rd);  text_str(&t, ", ");  text_dec(&t, simm); break;
    case OP_JMP:  text_str(&t, "JMP 0x");  text_hex(&t, imm, 2); break;
    case OP_JZ:   text_str(&t, "JZ 0x");   text_hex(&t, imm, 2); break;
    case OP_JNZ:  text_str(&t, "JNZ 0x");  text_hex(&t, imm, 2); break;
    case OP_JN:   text_str(&t, "JN 0x");   text_hex(&t, imm, 2); break;
    case OP_CALL: text_str(&t, "CALL 0x"); text_hex(&t, imm, 2); break;
    case OP_RET:  text_str(&t, "RET"); break;
    default:      text_str(&t, fn == STK_PUSH ? "PUSH " : "POP ");  put_reg(&t, rd); break;
    }
}

/* Name of the memory segment an address belongs to (see the memory map). */
static const char *segment(int a) {
    if (a < DATA_BASE)  return "text";
    if (a < HEAP_BASE)  return "data";
    if (a < STACK_BASE) return "heap";
    return "stack";
}

/* Binary text of a word in groups of four bits: "1001 1101 1000 0000". */
static void binary16(uint16_t w, char *out) {
    int k = 0;
    for (int bit = 15; bit >= 0; bit--) {
        out[k++] = (char)('0' + ((w >> bit) & 1));
        if (bit % 4 == 0 && bit) out[k++] = ' ';
    }
    out[k] = '\0';
}

/* ASCII view of a word: high byte then low byte. Bytes outside the
 * printable range 0x20..0x7E are shown as '.', e.g. 0x4142 -> "AB",
 * 0x2001 -> " .", 0x0078 -> ".x". */
static void ascii16(uint16_t w, char *out) {
    unsigned char hi = (unsigned char)(w >> 8), lo = (unsigned char)(w & 0xFF);
    out[0] = (hi >= 0x20 && hi <= 0x7E) ? (char)hi : '.';
    out[1] = (lo >= 0x20 && lo <= 0x7E) ? (char)lo : '.';
    out[2] = '\0';
}

/* Print the RAM block: text words, the data cells the program touched, and
 * the stack items currently pushed. `changed` (may be NULL) marks with "*"
 * the cells the last instruction wrote. */
static void print_memory(const CPU *cpu, const uint8_t *changed) {
    char bin[24], asc[3], text[40];
    printf("     %-5s %-6s %-7s %-20s %-5s %s\n", "Addr", "Seg", "Hex", "Binary", "ASCII",
           "Contents");
    printf(" %s\n", THIN);
    for (int a = 0; a < RAM_WORDS; a++) {
        int is_text  = a < cpu->text_words;
        int is_data  = cpu->watch[a] && a >= DATA_BASE && a < STACK_BASE;
        int is_stack = a >= cpu->sp && a < SP_INIT;
        if (!is_text && !is_data && !is_stack) continue;

        uint16_t w = cpu->ram[a];
        const char *mark = "";
        if (a == cpu->pc && !cpu->halted)        mark = "PC>";
        else if (a == cpu->sp && cpu->sp < SP_INIT) mark = "SP>";

        Text t;
        text_init(&t, text, (int)sizeof text);
        if (is_text) {
            disassemble(w, text, (int)sizeof text);            /* instruction */
        } else {
            text_dec(&t, w);                                   /* value       */
            if (w & 0x8000) {                                  /* also signed */
                text_str(&t, "  (signed ");
                text_dec(&t, (int)w - 0x10000);
                text_str(&t, ")");
            }
        }

        binary16(w, bin);
        ascii16(w, asc);
        printf(" %-4s0x%02X  %-6s 0x%04X  %s  |%s|  %s%s\n", mark, a, segment(a), w, bin, asc, text,
               (changed && changed[a]) ? "  *" : "");
    }
}

/* Register values as of the previous printout, so dump_step() can mark
 * the registers that the instruction just executed changed.            */
static uint16_t prev_r[16];
static int      prev_sp;
static uint8_t  prev_flags;

static void remember_registers(const CPU *cpu) {
    for (int i = 0; i < 16; i++) prev_r[i] = cpu->r[i];
    prev_sp    = cpu->sp;
    prev_flags = cpu->flags;
}

/* "*" if a value changed since the previous printout (only when marking). */
static char mark_if(int mark, int changed) { return (mark && changed) ? '*' : ' '; }

/* R0..R15 in two rows, then PC, IR, SP and the flags.
 * With mark = 1, a "*" follows every register, SP or flag that changed. */
/* ALU contents for the instruction just executed: operation, the two
 * operands and the result (all hex, result also in decimal). */
static void print_alu(const CPU *cpu) {
    if (!cpu->alu_used) {
        printf(" ALU: idle (this instruction did not use the ALU)\n");
        return;
    }
    printf(" ALU: %-3s  A=0x%04X  B=0x%04X  ->  result=0x%04X (%u)%s\n",
           cpu->alu_fn <= FN_CMP ? ALU_NAME[cpu->alu_fn] : "???", cpu->alu_a, cpu->alu_b,
           cpu->alu_out, cpu->alu_out, cpu->alu_fn == FN_CMP ? "  (CMP: flags only)" : "");
}

static void print_registers(const CPU *cpu, int mark) {
    for (int row = 0; row < 2; row++) {
        for (int i = row * 8; i < row * 8 + 8; i++)
            printf(" R%-2d=%04X%c", i, cpu->r[i], mark_if(mark, cpu->r[i] != prev_r[i]));
        printf("\n");
    }
    printf(" PC=0x%02X  IR=0x%04X  SP=0x%02X%c FLAGS:", cpu->pc, cpu->ir, cpu->sp,
           mark_if(mark, cpu->sp != prev_sp));
    static const struct { int bit; char name; } FLAG[] = {{F_Z, 'Z'}, {F_N, 'N'}, {F_C, 'C'}, {F_V, 'V'}};
    for (int k = 0; k < 4; k++)
        printf(" %c=%d%c", FLAG[k].name, cpu_flag(cpu, FLAG[k].bit),
               mark_if(mark, (cpu->flags ^ prev_flags) & FLAG[k].bit));
    printf("\n");
}

/* One-time key printed at the top of every trace. */
static void print_legend(void) {
    printf(" Legend:  PC> next instruction   SP> top of stack   "
           "* changed by the last instruction\n");
    printf("          ASCII = the word's two bytes as characters ('.' = not printable)\n");
    printf("          Contents = decoded instruction (text) or value (data/stack)\n");
    printf("          Registers in hex; FLAGS Z=zero N=negative C=carry V=overflow\n");
    printf("          1 step = 1 clock cycle: fetch -> decode -> execute (single-cycle CPU)\n");
}

/* Header + memory + registers right after the program is loaded. */
void dump_loaded(const CPU *cpu, const char *program_name) {
    printf("%s\n Program: %s  (loaded, before execution)\n%s\n", LINE, program_name, LINE);
    print_legend();
    printf("\n");
    print_memory(cpu, NULL);
    printf("\n");
    print_registers(cpu, 0);
    remember_registers(cpu);
    printf("\n");
}

/* Called by cpu_run() after EVERY instruction: shows which instruction ran,
 * then the memory block and registers with the changes marked "*". */
void dump_step(const CPU *cpu, const StepInfo *info) {
    char text[40];
    disassemble(info->word, text, (int)sizeof text);
    printf("%s\n Step %3ld | executed 0x%02X: %-20s (0x%04X)\n%s\n", LINE, info->step,
           info->addr, text, info->word, LINE);
    print_memory(cpu, info->changed);
    printf("\n");
    print_registers(cpu, 1);
    print_alu(cpu);
    remember_registers(cpu);
    printf("\n");
}

/* Memory and registers after HALT. */
void dump_final(const CPU *cpu) {
    printf("%s\n HALT after %ld instructions - final state\n%s\n", LINE, cpu->steps, LINE);
    print_memory(cpu, NULL);
    printf("\n");
    print_registers(cpu, 0);
}

/* ===========================================================================
 *  Load view (--load): how the assembler wrote each word into RAM, before
 *  any instruction runs. Text rows = every instruction; data rows = every
 *  nonzero word in the data/heap area (initial .word values).
 * ==========================================================================*/
void dump_load(const CPU *cpu, const char *name) {
    char bin[24], contents[48], label[32], labcol[32], equ[32];
    Text t;
    int a, data_words = 0, load_n = 0;

    for (a = DATA_BASE; a < STACK_BASE; a++)
        if (cpu->ram[a]) data_words++;

    printf("==== Loading %s into RAM  (assembler -> binary words -> RAM) ====\n", name);
    printf(" 1. Assemble  %s.asm -> %d instruction word%s + %d data word%s\n",
           name,
           cpu->text_words, cpu->text_words == 1 ? "" : "s",
           data_words, data_words == 1 ? "" : "s");
    printf(" 2. Load      each word is written to its address:\n");
    printf(" Load  Addr  Seg   Label  Hex     Binary               Contents\n");

    for (a = 0; a < cpu->text_words; a++) {
        uint16_t w = cpu->ram[a];
        load_n++;
        binary16(w, bin);
        disassemble(w, contents, (int)sizeof contents);
        text_init(&t, labcol, (int)sizeof labcol);
        if (asm_label_at(a, label, (int)sizeof label)) {
            text_str(&t, label);
            text_str(&t, ":");
        }
        printf(" %4d  0x%02X  %-5s %-6s 0x%04X  %s  %s\n",
               load_n, a, segment(a), labcol, w, bin, contents);
    }

    for (a = DATA_BASE; a < STACK_BASE; a++) {
        uint16_t w = cpu->ram[a];
        if (!w) continue;
        load_n++;
        binary16(w, bin);
        text_init(&t, contents, (int)sizeof contents);
        if (asm_equ_at(a, equ, (int)sizeof equ)) {
            text_str(&t, equ);
            text_str(&t, " = ");
        }
        text_dec(&t, w);
        text_str(&t, " (initial value)");
        printf(" %4d  0x%02X  %-5s %-6s 0x%04X  %s  %s\n",
               load_n, a, segment(a), "", w, bin, contents);
    }

    printf(" 3. Set registers  PC = 0x%02X", cpu->pc);
    if (asm_label_at(cpu->pc, label, (int)sizeof label))
        printf(" (%s)", label);
    printf("  SP = 0x%02X (stack empty)  R0-R15 = 0  FLAGS = 0\n", cpu->sp);
    printf(" 4. Ready     HEAP 0x%02X-0x%02X and STACK 0x%02X-0x%02X are empty (all 0x0000)\n",
           HEAP_BASE, STACK_BASE - 1, STACK_BASE, SP_INIT);
}

/* ===========================================================================
 *  Program-layout view: the FOUR segments (text, data, heap, stack), printed
 *  at load, after every CALL (one view per recursive call) and at the end.
 *  Used by "./cpu <program> --layout".
 * ==========================================================================*/

/* What each stack cell holds, remembered when it was pushed:
 * 'R' = return address (pushed by CALL), 'S' = saved register (PUSH). */
static char stack_kind[RAM_WORDS];
static int  stack_reg[RAM_WORDS];

/* Watch every step and remember who pushed each stack cell. */
void dump_note_step(const CPU *cpu, const StepInfo *info) {
    unsigned op = (info->word >> 12) & 0xF;
    if (op == OP_CALL) stack_kind[cpu->sp] = 'R';
    if (op == OP_STK && (info->word & 0xF) == STK_PUSH) {
        stack_kind[cpu->sp] = 'S';
        stack_reg[cpu->sp]  = (info->word >> 8) & 0xF;
    }
}

/* One memory row: address, hex, binary, ASCII, then a note. */
static void layout_row(const char *mark, int a, uint16_t w, const char *note) {
    char bin[24], asc[3];
    binary16(w, bin);
    ascii16(w, asc);
    printf("   %-4s0x%02X  0x%04X  %s  |%s|  %s\n", mark, a, w, bin, asc, note);
}

/* Section header line, e.g. "[ DATA   0x40-0x7F ]  2 words shown". */
static void layout_header(const char *name, int lo, int hi, const char *what) {
    printf(" [ %-5s 0x%02X-0x%02X ]  %s\n", name, lo, hi, what);
}

void dump_layout(const CPU *cpu, const char *title) {
    char note[48];
    Text t;
    int a;

    printf("%s\n %s   (step %ld)\n%s\n", LINE, title, cpu->steps, LINE);
    printf("   %-4s%-5s %-7s %-20s %-5s %s\n", "", "Addr", "Hex", "Binary", "ASCII", "Contents");

    /* TEXT: every instruction word of the program */
    layout_header("TEXT", TEXT_BASE, TEXT_END, "program instructions (binary)");
    for (a = 0; a < cpu->text_words; a++) {
        disassemble(cpu->ram[a], note, (int)sizeof note);
        layout_row((a == cpu->pc && !cpu->halted) ? "PC>" : "", a, cpu->ram[a], note);
    }

    /* DATA: the global variables the program reads or writes */
    layout_header("DATA", DATA_BASE, HEAP_BASE - 1, "global variables");
    for (a = DATA_BASE; a < HEAP_BASE; a++) {
        if (!cpu->watch[a]) continue;
        text_init(&t, note, (int)sizeof note);
        text_str(&t, "value ");
        text_dec(&t, cpu->ram[a]);
        layout_row("", a, cpu->ram[a], note);
    }

    /* HEAP: show used words, or one line saying it is empty */
    int heap_used = 0;
    for (a = HEAP_BASE; a < STACK_BASE; a++) if (cpu->ram[a]) heap_used++;
    if (!heap_used) {
        layout_header("HEAP", HEAP_BASE, STACK_BASE - 1, "empty: all 64 words are 0x0000 (no malloc)");
    } else {
        layout_header("HEAP", HEAP_BASE, STACK_BASE - 1, "dynamic data");
        for (a = HEAP_BASE; a < STACK_BASE; a++)
            if (cpu->ram[a]) layout_row("", a, cpu->ram[a], "");
    }

    /* STACK: live items from SP (top) up to 0xFE, each with what it holds */
    if (cpu->sp >= SP_INIT) {
        layout_header("STACK", STACK_BASE, SP_INIT, "empty (SP = 0xFF)");
    } else {
        text_init(&t, note, (int)sizeof note);
        text_dec(&t, SP_INIT - cpu->sp);
        text_str(&t, SP_INIT - cpu->sp == 1 ? " item" : " items");
        text_str(&t, ", grows down from 0xFF");
        layout_header("STACK", STACK_BASE, SP_INIT, note);
        for (a = cpu->sp; a < SP_INIT; a++) {
            text_init(&t, note, (int)sizeof note);
            if (stack_kind[a] == 'R') {
                text_str(&t, "return address -> 0x");
                text_hex(&t, cpu->ram[a], 2);
            } else if (stack_kind[a] == 'S') {
                text_str(&t, "saved R");
                text_dec(&t, stack_reg[a]);
                text_str(&t, " = ");
                text_dec(&t, cpu->ram[a]);
            } else {
                text_dec(&t, cpu->ram[a]);
            }
            layout_row(a == cpu->sp ? "SP>" : "", a, cpu->ram[a], note);
        }
    }
    printf("\n");
    print_registers(cpu, 0);
    printf("\n");
}
