# Expected layout — `fact_rec` (fact(5) = 120)

Answer key for the Program Layout & Execution simulator output. Every value was worked out by hand from
`programs/fact_rec.asm` and is checked by `tests/test_fact_rec.c` (`make test`).
Run it with `./cpu fact_rec --layout`.

**Memory map:** text `0x00–0x3F` · data `0x40–0x7F` · heap `0x80–0xBF` · stack `0xC0–0xFF` (SP starts at `0xFF`, grows down)

## Text segment (the same in all 12 views)

| Addr | Binary | Hex | Instruction | Label |
|------|--------|-----|-------------|-------|
| 0x00 | 0011 0001 0100 0000 | 3140 | `LD R1, [0x40]` | `main` |
| 0x01 | 1101 0000 0000 0100 | D004 | `CALL 0x04` | |
| 0x02 | 0100 0000 0100 0001 | 4041 | `ST 0x41, R0` | |
| 0x03 | 0000 0000 0000 0000 | 0000 | `HALT` | |
| 0x04 | 0010 0010 0000 0001 | 2201 | `LDI R2, 1` | `fact` |
| 0x05 | 0001 0001 0010 1001 | 1129 | `ALU R1, R2, CMP` | |
| 0x06 | 1010 0000 0000 1110 | A00E | `JZ 0x0E` | |
| 0x07 | 1100 0000 0000 1110 | C00E | `JN 0x0E` | |
| 0x08 | 1111 0001 0000 0000 | F100 | `PUSH R1` | |
| 0x09 | 1000 0001 1111 1111 | 81FF | `ADDI R1, -1` | |
| 0x0A | 1101 0000 0000 0100 | D004 | `CALL 0x04` | |
| 0x0B | 1111 0001 0000 0001 | F101 | `POP R1` | |
| 0x0C | 0001 0000 0001 0010 | 1012 | `ALU R0, R1, MUL` | |
| 0x0D | 1110 0000 0000 0000 | E000 | `RET` | |
| 0x0E | 0010 0000 0000 0001 | 2001 | `LDI R0, 1` | `base` |
| 0x0F | 1110 0000 0000 0000 | E000 | `RET` | |

16 words. The heap is not used: it is empty (all zero) in every view.

## The 12 views

A view is taken (1) at load, (2–6) right after each of the 5 `CALL fact` instructions,
(7–11) right after each of the 5 `RET`s as the recursion unwinds, and (12) after `HALT`.
"Step" = number of instructions executed so far.

| # | When | Step | PC | SP | R0 | R1 | Data 0x40 (n) | Data 0x41 (result) |
|---|------|------|----|----|----|----|---------------|--------------------|
| 1 | Load | 0 | 0x00 | 0xFF | 0x0000 | 0x0000 | 5 | 0 |
| 2 | Call 1: `fact(5)` | 2 | 0x04 | 0xFE | 0x0000 | 0x0005 | 5 | 0 |
| 3 | Call 2: `fact(4)` | 9 | 0x04 | 0xFC | 0x0000 | 0x0004 | 5 | 0 |
| 4 | Call 3: `fact(3)` | 16 | 0x04 | 0xFA | 0x0000 | 0x0003 | 5 | 0 |
| 5 | Call 4: `fact(2)` | 23 | 0x04 | 0xF8 | 0x0000 | 0x0002 | 5 | 0 |
| 6 | Call 5: `fact(1)` | 30 | 0x04 | 0xF6 | 0x0000 | 0x0001 | 5 | 0 |
| 7 | Ret: `fact(1)` → 1 (back to 0x0B) | 35 | 0x0B | 0xF7 | 0x0001 | 0x0001 | 5 | 0 |
| 8 | Ret: `fact(2)` → 2 (back to 0x0B) | 38 | 0x0B | 0xF9 | 0x0002 | 0x0002 | 5 | 0 |
| 9 | Ret: `fact(3)` → 6 (back to 0x0B) | 41 | 0x0B | 0xFB | 0x0006 | 0x0003 | 5 | 0 |
| 10 | Ret: `fact(4)` → 24 (back to 0x0B) | 44 | 0x0B | 0xFD | 0x0018 | 0x0004 | 5 | 0 |
| 11 | Ret: `fact(5)` → 120 (back to 0x02) | 47 | 0x02 | 0xFF | 0x0078 (120) | 0x0005 | 5 | 0 |
| 12 | End (after HALT) | 49 | 0x04 | 0xFF | 0x0078 (120) | 0x0005 | 5 | **120** |

## Stack contents while descending (views 1–6) and ascending (views 7–11)

Live cells only, from SP up to 0xFE. Bold = the cell pushed most recently (SP points to it)
on a call view, or the new top after a return.

| Addr | V1 | V2 fact(5) | V3 fact(4) | V4 fact(3) | V5 fact(2) | V6 fact(1) | V7 ret1 | V8 ret2 | V9 ret3 | V10 ret4 | V11/12 | Meaning |
|------|----|---|---|---|---|---|---|---|---|---|---|---|
| 0xF6 | | | | | | **0x000B** | | | | | | return addr after `CALL` (into fact(2)) |
| 0xF7 | | | | | | 2 | **2** | | | | | saved k of fact(2) |
| 0xF8 | | | | | **0x000B** | 0x000B | 0x000B | | | | | return addr (into fact(3)) |
| 0xF9 | | | | | 3 | 3 | 3 | **3** | | | | saved k of fact(3) |
| 0xFA | | | | **0x000B** | 0x000B | 0x000B | 0x000B | 0x000B | | | | return addr (into fact(4)) |
| 0xFB | | | | 4 | 4 | 4 | 4 | 4 | **4** | | | saved k of fact(4) |
| 0xFC | | | **0x000B** | 0x000B | 0x000B | 0x000B | 0x000B | 0x000B | 0x000B | | | return addr (into fact(5)) |
| 0xFD | | | 5 | 5 | 5 | 5 | 5 | 5 | 5 | **5** | | saved k of fact(5) |
| 0xFE | | **0x0002** | 0x0002 | 0x0002 | 0x0002 | 0x0002 | 0x0002 | 0x0002 | 0x0002 | 0x0002 | | return addr into `main` |
| 0xFF | — | — | — | — | — | — | — | — | — | — | — | not used (SP starts here) |

An empty cell means "not on the stack in that view". In views 11 and 12 the stack is empty
(SP = 0xFF). The old values are still in RAM below SP but are no longer part of the stack, so
the simulator does not show them. Stack labels in `--layout` ("return address" / "saved R1")
stay correct after POP/RET because only the live range `[SP, 0xFE]` is printed.

**Stack size:** 1 return address + 4 × (saved k + return address) = 9 words at the deepest point (0xF6–0xFE).

## Returning (unwinding) — R0 after each `ALU R0, R1, MUL`, then RET

| Returning from | Returns to | POP gives R1 | R0 after MUL | RET step | SP after RET |
|----------------|-----------|--------------|--------------|----------|--------------|
| `fact(1)` (base case: `LDI R0, 1`) | fact(2) at 0x0B | | 1 | 35 | 0xF7 |
| `fact(2)` | fact(3) at 0x0B | 2 | 2 × 1 = **2** | 38 | 0xF9 |
| `fact(3)` | fact(4) at 0x0B | 3 | 3 × 2 = **6** | 41 | 0xFB |
| `fact(4)` | fact(5) at 0x0B | 4 | 4 × 6 = **24** | 44 | 0xFD |
| `fact(5)` | `main` (0x02) | 5 | 5 × 24 = **120** | 47 | 0xFF |

Then `ST 0x41, R0` (step 48) writes 120 to data cell `0x41` and `HALT` (step 49) stops the CPU.

## Summary of the 12 views (`./cpu fact_rec --layout`)

Printed after View 12. Stack items = `0xFF - SP`.

| View | Step | Event | SP | R1 | R0 | Stack items | result (0x41) |
|------|------|-------|----|----|----|-------------|----------------|
| 1 | 0 | loaded | 0xFF | 0 | 0 | 0 | 0 |
| 2 | 2 | call fact(5) | 0xFE | 5 | 0 | 1 | 0 |
| 3 | 9 | call fact(4) | 0xFC | 4 | 0 | 3 | 0 |
| 4 | 16 | call fact(3) | 0xFA | 3 | 0 | 5 | 0 |
| 5 | 23 | call fact(2) | 0xF8 | 2 | 0 | 7 | 0 |
| 6 | 30 | call fact(1) | 0xF6 | 1 | 0 | 9 | 0 |
| 7 | 35 | ret fact(1)=1 | 0xF7 | 1 | 1 | 8 | 0 |
| 8 | 38 | ret fact(2)=2 | 0xF9 | 2 | 2 | 6 | 0 |
| 9 | 41 | ret fact(3)=6 | 0xFB | 3 | 6 | 4 | 0 |
| 10 | 44 | ret fact(4)=24 | 0xFD | 4 | 24 | 2 | 0 |
| 11 | 47 | ret fact(5)=120 | 0xFF | 5 | 120 | 0 | 0 |
| 12 | 49 | end (HALT) | 0xFF | 5 | 120 | 0 | 120 |

## Flags (for reference)

Views 2–6: Z = 0, N = 0 (the last flag-setting instruction before each call is `ADDI R1, -1`, which gives a non-zero positive k).
View 1 (load): all flags 0.
