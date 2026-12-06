# Team 02 CPU simulator — CMPE 220
#
#   make            build ./cpu
#   make run        full trace of fact_rec (every instruction)
#   make load       fact_rec: how the executable is loaded into RAM
#   make layout     fact_rec: the 4 segments at load, every CALL/RET, and end
#   make test       build and run the unit tests
#   make traces     save full step-by-step traces to output/
#   make zip        build program_layout_team02.zip from the last commit
#   make clean      remove build files

CC      ?= gcc
# -fno-builtin: stop gcc from replacing our own loops with C library calls
#               (e.g. str_len -> strlen); only printf may be linked.
# -fno-stack-protector: no hidden __stack_chk_fail library call either.
CFLAGS  ?= -std=c99 -Wall -Wextra -O2 -fno-builtin -fno-stack-protector
SRC     = programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c
HEADERS = programs/isa.h programs/assembler.h programs/cpu.h programs/dump.h programs/util.h programs/programs.h

all: cpu

cpu: $(SRC) programs/main.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) programs/main.c

test_cpu: $(SRC) tests/test_cpu.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) tests/test_cpu.c

test_fact_rec: $(SRC) tests/test_fact_rec.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) tests/test_fact_rec.c

run: cpu
	./cpu fact_rec

load: cpu
	./cpu fact_rec --load

layout: cpu
	./cpu fact_rec --layout

test: test_cpu test_fact_rec
	./test_cpu
	./test_fact_rec

traces: cpu
	mkdir -p output
	./cpu fact_rec > output/fact_rec_trace.txt
	./cpu fact_rec --load > output/fact_rec_load.txt
	./cpu fact_rec --layout > output/fact_rec_layout.txt

clean:
	rm -f cpu test_cpu test_fact_rec cpu.exe test_cpu.exe test_fact_rec.exe

# Submission archive from HEAD (commit first so the zip has your latest work).
zip: clean
	git archive --format=zip --prefix=program_layout_team02/ -o program_layout_team02.zip HEAD -- . ':(exclude)Program_Layout_Team02.pdf'

.PHONY: all run load layout test traces zip clean
