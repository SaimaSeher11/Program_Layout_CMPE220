/* ============================================================================
 *  programs.h  —  the assembly programs built into the simulator
 *  Run one by name:   ./cpu fact_rec      ./cpu fact_rec --layout
 * ==========================================================================*/
#ifndef PROGRAMS_H
#define PROGRAMS_H

int         program_count(void);               /* how many programs exist       */
const char *program_name(int i);               /* name of program i (0-based)   */
const char *program_source(const char *name);  /* its assembly text, or 0 if the
                                                  name is unknown               */

#endif /* PROGRAMS_H */
