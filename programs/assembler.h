/* ============================================================================
 *  assembler.h  —  Team 02 two-pass assembler (owner: Saima Ashraf)
 * ----------------------------------------------------------------------------
 *  Turns assembly SOURCE TEXT (a '\0'-terminated string) into 16-bit machine
 *  words. It never opens a file: the programs live inside the program as
 *  strings (see programs.c), because the course allows no library functions
 *  except printing.
 *
 *  Returns the number of words written to ram[0..], or -1 after printing a
 *  message that names the source line. Nothing is kept on error.
 * ==========================================================================*/
#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <stdint.h>

int assemble(const char *source, uint16_t *ram, int ram_words);

/* After a successful assemble(): 1 and copy the label name if a label is at
 * addr; 0 if none. .equ names are not labels. */
int asm_label_at(int addr, char *out, int cap);

/* After a successful assemble(): 1 and copy the .equ name bound to addr. */
int asm_equ_at(int addr, char *out, int cap);

#endif /* ASSEMBLER_H */
