# Program Layout & Execution — CMPE 220 (Team 02)

**Team 02:** Saima Ashraf · Geeshitha Mamidi · Anupama Singh

A recursive factorial, `fact(5) = 120`, running on our own 16-bit CPU. The simulator loads the program into a 256-word memory, runs it, and prints the memory (text, data, heap and stack) so you can see how the program layout changes with every recursive call.

- The program in C: [`programs/fact_rec.c`](programs/fact_rec.c)
- The same program in our assembly: [`programs/fact_rec.asm`](programs/fact_rec.asm)
- C ↔ assembly table: [`docs/TRANSLATION_fact_rec.md`](docs/TRANSLATION_fact_rec.md)
- Expected memory in every view: [`docs/EXPECTED_LAYOUT.md`](docs/EXPECTED_LAYOUT.md)
- Stack-frame diagram: [`docs/diagrams/fig4_stack_frames.png`](docs/diagrams/fig4_stack_frames.png)
- Instruction set: [`docs/isa/FINALIZED_ISA.md`](docs/isa/FINALIZED_ISA.md)

## How to run

Requires a C compiler (`gcc` or `clang`) and `make`. No other libraries.

```bash
unzip program_layout_team02.zip
cd program_layout_team02

make                  # builds ./cpu
./cpu fact_rec        # runs fact(5): RAM[0x41] = 120
```

Without `make`, build with one command:

```bash
gcc -std=c99 -O2 -Iprograms -o cpu programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c programs/main.c
```

| Command | What it does |
| --- | --- |
| `./cpu fact_rec` | Print the memory after load, after **every** instruction, and at the end |
| `./cpu fact_rec --quiet` | Print only the loaded and final memory |
| `./cpu fact_rec > fact_rec_output.txt` | Save the output to a file |
| `make test` | Build and run the tests (they check every value in `docs/EXPECTED_LAYOUT.md`) |

The program is chosen by name. Its assembly text is built into the simulator (`programs/programs.c`; the same text is in `programs/fact_rec.asm`), because the course allows no library function except printing. The simulator uses only `printf`.

## Memory map

| Segment | Addresses | What `fact_rec` keeps there |
| --- | --- | --- |
| Text | `0x00`–`0x3F` | the 16 instruction words |
| Data | `0x40`–`0x7F` | `n` (`0x40`, starts at 5) and `result` (`0x41`) |
| Heap | `0x80`–`0xBF` | not used (stays empty) |
| Stack | `0xC0`–`0xFF` | return addresses and saved values of k (SP starts at `0xFF`, grows down) |

## Reading the output

```
     Addr  Seg    Hex     Binary               Contents
 PC> 0x04  text   0x81FF  1000 0001 1111 1111  ADDI R1, -1
     0x40  data   0x9D80  1001 1101 1000 0000  40320  (signed -25216)  *
 R0 =0008  R1 =0008  R2 =0007* R3 =0000 ...
 PC=0x05  IR=0x82FF  SP=0xFF  FLAGS: Z=0  N=0  C=1* V=0
```

| Mark | Meaning |
| --- | --- |
| `PC>` | Next instruction to be fetched |
| `SP>` | Top of the stack (most recently pushed item) |
| `*` | Cell, register, SP or flag changed by the instruction just executed |
| Contents | Text segment: decoded instruction · Data segment: value |

Each trace starts with a short legend explaining these marks.

Below each memory block: registers R0–R15 (hex), PC, IR, SP and the flags Z, N, C, V.

## Repository layout

| Path | Purpose | Owner |
| --- | --- | --- |
| `programs/fact_rec.c`, `fact_rec.asm` | Recursive fact(5) in C and its hand translation | Saima |
| `programs/isa.h` | Instruction set constants | Saima |
| `programs/assembler.c`, `.h` | Two-pass assembler: assembly text → 16-bit words in RAM | Saima |
| `programs/util.c`, `.h` | Our own string, number and text helpers (replace the C library) | Saima |
| `programs/programs.c`, `.h` | The assembly programs, stored as strings and looked up by name | Saima |
| `programs/cpu.c`, `.h` | CPU core: registers, flags, stack, fetch → decode → execute | Anupama |
| `programs/main.c` | Command-line entry point (`./cpu <name>`) | Anupama |
| `programs/dump.c`, `.h` | Memory and register printouts | Anupama / Geeshitha |
| `tests/test_cpu.c` | Unit tests for the CPU | Anupama |
| `tests/test_fact_rec.c` | Checks the encoding, the stack at every call, and the result | Saima |
| `docs/` | ISA, diagrams, C ↔ assembly table, expected layout | Saima |
| `output/fact_rec_trace.txt` | Saved output of `./cpu fact_rec` | — |
| `Makefile` | Build, run and test targets | Anupama |
