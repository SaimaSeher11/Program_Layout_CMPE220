# Team 02 Program Layout & Execution — CMPE 220

**Team 02:** Saima Ashraf · Geeshitha Mamidi · Anupama Singh

A recursive C function, `fact(5)`, hand-translated to the assembly language of our own 16-bit CPU and run on our CPU simulator (written in C). The program is loaded into a 256-word RAM in binary, and the four segments of the program layout (text, data, heap, stack) are shown at load, at every recursive call, after every return as the stack unwinds, and at the end.

| File | What it is |
| --- | --- |
| `programs/fact_rec.c` | The recursive function `fact` and `main` that calls it, in C |
| `programs/fact_rec.asm` | Its hand translation to our assembly |

## How to compile and run

Requires a C compiler (`gcc` or `clang`) and `make`. No other libraries.

```bash
unzip program_layout_team02.zip
cd program_layout_team02

make                      # builds ./cpu
./cpu fact_rec --load     # how the executable is written into RAM
./cpu fact_rec --layout   # 12 views + summary table
./cpu fact_rec            # full trace: memory after every instruction
```

Without `make`, build with one command:

```bash
gcc -std=c99 -O2 -fno-builtin -fno-stack-protector -Iprograms -o cpu programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c programs/main.c
```

| Command | What it does |
| --- | --- |
| `./cpu fact_rec --load` | How the assembler loads each word into RAM (then exits) |
| `./cpu fact_rec --layout` | 12 views (load, 5 calls, 5 returns, end) plus a summary table |
| `./cpu fact_rec` | Memory after load, after **every** instruction, and at the end |
| `./cpu fact_rec --quiet` | Only the loaded and final memory |
| `make load` | Same as `./cpu fact_rec --load` |
| `make layout` | Same as `./cpu fact_rec --layout` |
| `make test` | Build and run the unit tests |
| `make traces` | Regenerate the saved outputs in `output/` |
| `make zip` | Build `program_layout_team02.zip` from the **last commit** (commit first; the PDF is not included) |

The C library is used for `printf` only. The program's assembly text is built into the simulator (`programs/programs.c`; the same text is in `programs/fact_rec.asm`). `-fno-builtin` stops the compiler from turning our own loops into C library calls.

## Memory map

| Segment | Addresses | Holds |
| --- | --- | --- |
| Text | `0x00`–`0x3F` | instructions (the executable, in binary) |
| Data | `0x40`–`0x7F` | globals: `n` at `0x40`, `result` at `0x41` |
| Heap | `0x80`–`0xBF` | not used (no `malloc`) |
| Stack | `0xC0`–`0xFF` | return addresses and saved `k` (SP starts at `0xFF`, grows down) |

## Sample output

`--load` (how the executable lands in RAM):

```
==== Loading fact_rec into RAM  (assembler -> binary words -> RAM) ====
 1. Assemble  fact_rec.asm -> 16 instruction words + 1 data word
 2. Load      each word is written to its address:
 Load  Addr  Seg   Label  Hex     Binary               Contents
    1  0x00  text  main:  0x3140  0011 0001 0100 0000  LD R1, [0x40]
    2  0x01  text         0xD004  1101 0000 0000 0100  CALL 0x04
    5  0x04  text  fact:  0x2201  0010 0010 0000 0001  LDI R2, 1
   17  0x40  data         0x0005  0000 0000 0000 0101  n = 5 (initial value)
 3. Set registers  PC = 0x00 (main)  SP = 0xFF (stack empty)  R0-R15 = 0  FLAGS = 0
 4. Ready     HEAP 0x80-0xBF and STACK 0xC0-0xFF are empty (all 0x0000)
```

`--layout` View 3 (after the second CALL; stack has grown):

```
 View 3: call #2 entered (argument R1 = 4)   (step 9)
 [ TEXT  0x00-0x3F ]  program instructions (binary)
       0x00  0x3140  0011 0001 0100 0000  |1@|  LD R1, [0x40]
       ...
 [ DATA  0x40-0x7F ]  global variables
       0x40  0x0005  0000 0000 0000 0101  |..|  value 5
       0x41  0x0000  0000 0000 0000 0000  |..|  value 0
 [ HEAP  0x80-0xBF ]  empty: all 64 words are 0x0000 (no malloc)
 [ STACK 0xC0-0xFF ]  3 items, grows down from 0xFF
   SP> 0xFC  0x000B  0000 0000 0000 1011  |..|  return address -> 0x0B
       0xFD  0x0005  0000 0000 0000 0101  |..|  saved R1 = 5
       0xFE  0x0002  0000 0000 0000 0010  |..|  return address -> 0x02
```

`--layout` ends with a summary of all 12 views (load, 5 calls, 5 returns, end).

## Reading the output

| Mark / column | Meaning |
| --- | --- |
| `PC>` | Next instruction to be fetched |
| `SP>` | Top of the stack |
| Label (`--load`) | Assembler label at that address (`main:`, `fact:`, …), blank if none |
| ASCII | The word's two bytes as characters (`.` = not printable) |
| Contents | Text: decoded instruction · Data: value · Stack: return address or saved register |
| Summary: View / Step | View number and instruction count when that view was taken |
| Summary: Event | What happened (`loaded`, `call fact(k)`, `ret fact(k)=V`, `end (HALT)`) |
| Summary: SP / R1 / R0 | Stack pointer and registers at that view |
| Summary: Stack items | `0xFF - SP` (how many words are on the stack) |
| Summary: result (0x41) | Global `result` in data memory |
| `*` (full trace) | Cell, register, SP or flag changed by the instruction just executed |

## Files

| Path | Purpose | Owner |
| --- | --- | --- |
| `programs/isa.h` | Instruction set constants (opcodes, ALU functions, memory map) | Saima |
| `programs/assembler.c`, `.h` | Two-pass assembler: assembly text → 16-bit words in RAM | Saima |
| `programs/util.c`, `.h` | Our own string, number and text helpers (replace the C library) | Saima |
| `programs/programs.c`, `.h` | The assembly programs, stored as strings and looked up by name | Saima |
| `programs/fact_rec.c`, `fact_rec.asm` | Recursive fact(5) in C and its hand translation | Saima |
| `programs/cpu.c`, `.h` | CPU core: registers, flags, stack, fetch → decode → execute | Anupama |
| `programs/main.c` | Command-line entry point (`./cpu <name>`, `--load`, `--layout`) | Anupama |
| `programs/dump.c`, `.h` | Memory printouts (hex, binary, ASCII, decoded) and the four-segment layout views | Geeshitha |
| `tests/test_cpu.c` | Unit tests for every instruction of the CPU this program runs on | Anupama |
| `tests/test_fact_rec.c` | Checks encoding, stack at every call/return, and result of `fact_rec` | Saima |
| `docs/EXPECTED_LAYOUT.md` | Expected stack (addresses, values) and data segment for the views | Saima |
| `docs/TRANSLATION_fact_rec.md` | C and assembly side by side, line by line | Saima |
| `output/fact_rec_trace.txt` | Saved full trace of `./cpu fact_rec` | Geeshitha |
| `output/fact_rec_load.txt` | Saved output of `./cpu fact_rec --load` | Geeshitha |
| `output/fact_rec_layout.txt` | Saved output of `./cpu fact_rec --layout` | Geeshitha |
| `Makefile` | Build, run and test targets | Anupama |
| `docs/diagrams/fig5_program_layout.png`, `.svg` | Program-layout diagram (Figure 1) | Geeshitha |
| `docs/diagrams/fig4_stack_frames.png`, `.svg` | Stack-frame diagram (Figure 3) | Saima |
| `Program_Layout_Team02.pdf` | Report: fact_rec in C and assembly, 4 segments at load / each call / end, contributions (submitted separately on Canvas) | Geeshitha |
