# CPU Design — CMPE 220 (Team 02)

**Team 02:** Saima Ashraf · Geeshitha Mamidi · Anupama Singh

A 16-bit CPU of our own design, simulated in C. The simulator loads a program into a 256-word RAM, runs it one instruction at a time, and after **every** instruction prints the memory block (hex, binary, ASCII, decoded) and the registers.

| Program | Written in | Computes | Steps |
| --- | --- | --- | --- |
| `exp` | Our assembly, directly (`programs/exp.asm`) | 8² = 64 | 29 |
| `fact` | C (`programs/fact.c`), hand-translated to `programs/fact.asm` | 8! = 40320 | 33 |
| `fact_rec` | C (`programs/fact_rec.c`), hand-translated to `programs/fact_rec.asm` | fact(5) = 120, recursive (stack demo) | 49 |

## How to compile and run

Requires a C compiler (`gcc` or `clang`) and `make`. No other libraries.

```bash
unzip cpu_design_team02.zip
cd cpu_design_team02

make                      # builds ./cpu
./cpu exp                 # 8^2 (written in our assembly): RAM[0x40] = 64
./cpu fact                # 8!  (written in C, translated): RAM[0x40] = 40320
```

Without `make`, build with one command:

```bash
gcc -std=c99 -O2 -fno-builtin -Iprograms -o cpu programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c programs/main.c
```

| Command | What it does |
| --- | --- |
| `./cpu <program>` | Memory after load, after **every** instruction, and at the end |
| `./cpu <program> --quiet` | Only the loaded and final memory |
| `./cpu <program> > out.txt` | Save the output to a file |
| `make run` | Run all three programs |
| `make test` | Build and run the unit tests |
| `make traces` | Regenerate the saved outputs in `output/` |

The C library is used for `printf` only. Programs are chosen by name because their assembly text is built into the simulator (`programs/programs.c`; the same text is in the `.asm` files). `-fno-builtin` stops the compiler from turning our own loops into C library calls.

## Memory map

| Segment | Addresses | Holds |
| --- | --- | --- |
| Text | `0x00`–`0x3F` | instructions |
| Data | `0x40`–`0x7F` | results (`exp`, `fact`: `0x40`) and globals (`fact_rec`: `n` at `0x40`, `result` at `0x41`) |
| Heap | `0x80`–`0xBF` | not used |
| Stack | `0xC0`–`0xFF` | return addresses and saved values (SP starts at `0xFF`, grows down) |

## Reading the output

Full trace, step 11 of `./cpu fact`:

```
 Step  11 | executed 0x06: JNZ 0x03             (0xB003)
     Addr  Seg    Hex     Binary               ASCII Contents
 PC> 0x03  text   0x1012  0001 0000 0001 0010  |..|  ALU R0, R1, MUL
     0x07  text   0x4040  0100 0000 0100 0000  |@@|  ST 0x40, R0
     0x40  data   0x0000  0000 0000 0000 0000  |..|  0
 R0 =0038  R1 =0006  R2 =0000  R3 =0001 ...
 PC=0x03  IR=0xB003  SP=0xFF  FLAGS: Z=0  N=0  C=0  V=0
```

| Mark / column | Meaning |
| --- | --- |
| `PC>` | Next instruction to be fetched |
| `SP>` | Top of the stack |
| `*` | Cell, register, SP or flag changed by the instruction just executed |
| ASCII | The word's two bytes as characters (`.` = not printable) |
| Contents | Text: decoded instruction · Data/stack: value (and signed value if negative) |

## Files

| Path | Purpose | Owner |
| --- | --- | --- |
| `programs/isa.h` | Instruction set constants (opcodes, ALU functions, memory map) | Saima |
| `programs/assembler.c`, `.h` | Two-pass assembler: assembly text → 16-bit words in RAM | Saima |
| `programs/util.c`, `.h` | Our own string, number and text helpers (replace the C library) | Saima |
| `programs/programs.c`, `.h` | The assembly programs, stored as strings and looked up by name | Saima |
| `programs/exp.asm` | 8² written directly in our assembly | Saima |
| `programs/fact.c`, `fact.asm` | 8! in C and its hand translation | Saima |
| `programs/fact_rec.c`, `fact_rec.asm` | Recursive fact(5) in C and its hand translation | Saima |
| `programs/cpu.c`, `.h` | CPU core: registers, flags, stack, fetch → decode → execute | Anupama |
| `programs/main.c` | Command-line entry point (`./cpu <name>`) | Anupama |
| `programs/dump.c`, `.h` | Memory and register printouts (hex, binary, ASCII, decoded) | Anupama / Geeshitha |
| `tests/test_cpu.c` | Unit tests for the CPU | Anupama |
| `tests/test_fact_rec.c` | Checks encoding, stack at every call, and result of `fact_rec` | Saima |
| `output/*_trace.txt` | Saved output of each program | — |
| `Makefile` | Build, run and test targets | Anupama |
| `docs/diagrams/` | CPU, instruction-format and cycle diagrams (PNG + SVG) | Team |
| `CPU_Design_Team02.pdf` | Report: CPU diagram, instruction encoding, traces, contributions | Team |
