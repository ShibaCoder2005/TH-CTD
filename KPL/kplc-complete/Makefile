CFLAGS = -c -Wall
CC = gcc

OBJS = main.o parser.o scanner.o reader.o charcode.o token.o error.o symtab.o semantics.o debug.o instructions.o codegen.o

all: kplc kplrun

kplc: ${OBJS}
	${CC} ${OBJS} -o kplc

# The virtual machine lives in interpreter/ (it has its own instructions.c)
VM_SRCS = interpreter/main.c interpreter/VM_duongnn.c interpreter/instructions.c

kplrun: ${VM_SRCS} interpreter/vm_duongnn.h interpreter/instructions.h
	${CC} -Wall ${VM_SRCS} -o kplrun

.PHONY: all test clean

%.o: %.c
	${CC} ${CFLAGS} $<

# Dich tests/*.kpl sang RV32IM, chay bang RARS, doi chieu stdout voi may ngan xep.
# Bien RARS_JAR tro toi rars.jar (mac dinh: ban trong thu muc rars ben canh).
JAVA ?= java
RARS_JAR ?= ../../rars/rars.jar

test: kplc
	@JAVA="$(JAVA)" RARS_JAR="$(RARS_JAR)" sh test_riscv.sh

clean:
	rm -f *.o *~ kplc kplrun kplc.exe kplrun.exe tests/*.out
	rm -rf tests/asm tests/got
