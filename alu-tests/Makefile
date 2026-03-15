NAME = alutest
SRCS = build/alu_test.c
include /home/zzj/prj/ic-competition2/abstract-machine/Makefile

GENERATOR = build/gen_alu_test

$(GENERATOR): gen_alu_test.c
	gcc -O2 -Wall -Werror $^ -o $@

$(SRCS): $(GENERATOR)
	$^ > $@
