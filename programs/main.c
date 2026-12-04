/* ============================================================================
 *  main.c  —  command-line entry point for the Team 02 CPU simulator
 *  Owner: Anupama Singh
 * ----------------------------------------------------------------------------
 *  ./cpu fact_rec            full trace: RAM after every instruction
 *  ./cpu fact_rec --quiet    only the loaded and final RAM
 *  ./cpu fact_rec --load     how the executable is written into RAM, then exit
 *  ./cpu fact_rec --layout   load view, then 4 segments at load / CALL / RET / end
 *
 *  The program is chosen by NAME (fact_rec): the assembly text is built into
 *  the simulator (programs.c) because we may not use library file functions.
 *  Output and messages use printf only.
 * ==========================================================================*/
#include <stdio.h>      /* printf only */

#include "cpu.h"
#include "dump.h"
#include "programs.h"
#include "util.h"

/* One row of the --layout summary table (fixed array; no malloc). */
#define MAX_VIEWS 32
typedef struct {
    int      view;
    long     step;
    char     event[24];
    int      sp;
    uint16_t r0, r1, result;
} ViewRow;

static ViewRow g_views[MAX_VIEWS];
static int     g_nviews = 0;
static int     calls = 0, rets = 0;

/* Snapshot the CPU into the next summary row. */
static void record_view(const CPU *cpu, const char *event) {
    if (g_nviews >= MAX_VIEWS) return;
    ViewRow *row = &g_views[g_nviews];
    row->view = g_nviews + 1;
    row->step = cpu->steps;
    str_copy(row->event, (int)sizeof row->event, event);
    row->sp = cpu->sp;
    row->r0 = cpu->r[0];
    row->r1 = cpu->r[1];
    row->result = cpu->ram[0x41];
    g_nviews++;
}

static void print_summary(void) {
    printf("\n==== Summary of the %d views ====\n", g_nviews);
    printf("  View  Step  Event                   SP    R1  R0   Stack items  result (0x41)\n");
    for (int i = 0; i < g_nviews; i++) {
        ViewRow *r = &g_views[i];
        printf(" %5d %5ld  %-22s  0x%02X %3u %4u %7d %12u\n",
               r->view, r->step, r->event, r->sp,
               (unsigned)r->r1, (unsigned)r->r0,
               SP_INIT - r->sp, (unsigned)r->result);
    }
}

/* --layout hook: after every instruction, remember stack pushes; print a view
 * when a CALL entered or a RET returned (so the stack grows and shrinks). */
static void layout_hook(const CPU *cpu, const StepInfo *info) {
    dump_note_step(cpu, info);
    unsigned op = (info->word >> 12) & 0xF;
    if (op != OP_CALL && op != OP_RET) return;

    char title[80], event[24];
    Text t;
    text_init(&t, title, (int)sizeof title);
    if (op == OP_CALL) {
        calls++;
        text_str(&t, "View ");
        text_dec(&t, calls + rets + 1);
        text_str(&t, ": call #");
        text_dec(&t, calls);
        text_str(&t, " entered (argument R1 = ");
        text_dec(&t, cpu->r[1]);
        text_str(&t, ")");

        text_init(&t, event, (int)sizeof event);
        text_str(&t, "call fact(");
        text_dec(&t, cpu->r[1]);
        text_str(&t, ")");
    } else {
        rets++;
        text_str(&t, "View ");
        text_dec(&t, calls + rets + 1);
        text_str(&t, ": fact(");
        text_dec(&t, cpu->r[1]);
        text_str(&t, ") returned R0 = ");
        text_dec(&t, cpu->r[0]);
        text_str(&t, "  (back to 0x");
        text_hex(&t, (unsigned long)cpu->pc, 2);
        text_str(&t, ")");

        text_init(&t, event, (int)sizeof event);
        text_str(&t, "ret fact(");
        text_dec(&t, cpu->r[1]);
        text_str(&t, ")=");
        text_dec(&t, cpu->r[0]);
    }
    record_view(cpu, event);
    dump_layout(cpu, title);
}

static void usage(const char *self) {
    printf("usage: %s <program> [--quiet] [--load] [--layout] [--max-steps N]\n", self);
    printf("  programs:     ");
    for (int i = 0; i < program_count(); i++) printf("%s ", program_name(i));
    printf("\n");
    printf("  --quiet        print only the loaded and final memory\n");
    printf("  --load         show how the executable is loaded into RAM, then exit\n");
    printf("  --layout       print the load view, then the 4 segments (text, data,\n");
    printf("                 heap, stack) at load, after every CALL and RET, and at end\n");
    printf("  --max-steps N  stop after N instructions (default 10000)\n");
}

int main(int argc, char **argv) {
    const char *name = 0;
    int quiet = 0, layout = 0, load_only = 0;
    long max_steps = 10000;

    for (int i = 1; i < argc; i++) {
        if (str_eq(argv[i], "--quiet")) {
            quiet = 1;
        } else if (str_eq(argv[i], "--load")) {
            load_only = 1;
        } else if (str_eq(argv[i], "--layout")) {
            layout = 1;
        } else if (str_eq(argv[i], "--max-steps") && i + 1 < argc) {
            if (!parse_num(argv[++i], &max_steps)) { usage(argv[0]); return 2; }
        } else if (argv[i][0] == '-' || name) {
            usage(argv[0]);
            return 2;
        } else {
            name = argv[i];
        }
    }
    if (!name) { usage(argv[0]); return 2; }

    const char *source = program_source(name);
    if (!source) {
        printf("Error: no program named '%s'\n", name);
        usage(argv[0]);
        return 2;
    }

    static CPU cpu;                    /* static: keeps the 256-word RAM off the stack */
    if (cpu_load(&cpu, source) < 0) {
        printf("Error: %s\n", cpu.error);
        return 1;
    }

    if (load_only) {                   /* how the executable landed in RAM */
        dump_load(&cpu, name);
        return 0;
    }

    if (layout) {                      /* program-layout views only */
        printf("Program: %s   Memory map: TEXT 0x00-0x3F  DATA 0x40-0x7F  "
               "HEAP 0x80-0xBF  STACK 0xC0-0xFF\n", name);
        printf("Marks: PC> next instruction   SP> top of stack   "
               "ASCII = 2 bytes ('.' = not printable)\n\n");
        dump_load(&cpu, name);
        printf("\n");
        record_view(&cpu, "loaded");
        dump_layout(&cpu, "View 1: program loaded, before execution");
        if (cpu_run(&cpu, max_steps, layout_hook) < 0) {
            printf("CPU error at step %ld: %s\n", cpu.steps + 1, cpu.error);
            return 1;
        }
        char title[48];
        Text t;
        text_init(&t, title, (int)sizeof title);
        text_str(&t, "View ");
        text_dec(&t, calls + rets + 2);
        text_str(&t, ": end of program (after HALT)");
        record_view(&cpu, "end (HALT)");
        dump_layout(&cpu, title);
        print_summary();
        return 0;
    }

    dump_loaded(&cpu, name);           /* full trace: every instruction */
    if (cpu_run(&cpu, max_steps, quiet ? 0 : dump_step) < 0) {
        printf("CPU error at step %ld: %s\n", cpu.steps + 1, cpu.error);
        return 1;
    }
    dump_final(&cpu);
    return 0;
}
