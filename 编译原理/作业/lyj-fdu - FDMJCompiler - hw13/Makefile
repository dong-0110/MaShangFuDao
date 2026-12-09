CC       = @gcc
RM       = @rm -f
LEX      = @lex
YACC     = @yacc
CLANG    = @clang-14
LLVMLINK = @llvm-link-14
LLI      = @lli-14
ARMCC    = @arm-linux-gnueabihf-gcc
QEMU     = @qemu-arm

SRCS_O = armgen.o assem.o assemblock.o bg.o canon.o env.o fdmjast.o flowgraph.o frame.o graph.o \
		 ig.o liveness.o llvmgen.o pr_linearized.o pr_tree_readable.o printast.o printtreep.o \
		 regalloc.o semant.o ssa.o symbol.o table.o temp.o translate.o treep.o types.o util.o

TESTCASES_DIR       = tests
TESTCASES_FMJ       = $(wildcard $(TESTCASES_DIR)/*.fmj)
TESTCASES_S_OUTPUT  = $(patsubst $(TESTCASES_DIR)/%.fmj, $(TESTCASES_DIR)/%.s.output, $(TESTCASES_FMJ))
TESTCASES_S         = $(patsubst $(TESTCASES_DIR)/%.fmj, $(TESTCASES_DIR)/%.s, $(TESTCASES_FMJ))
TESTCASES_LL_OUTPUT = $(patsubst $(TESTCASES_DIR)/%.fmj, $(TESTCASES_DIR)/%.ll.output, $(TESTCASES_FMJ))
TESTCASES_LL        = $(patsubst $(TESTCASES_DIR)/%.fmj, $(TESTCASES_DIR)/%.ll, $(TESTCASES_FMJ))

.SECONDARY: $(TESTCASES_S_OUTPUT) $(TESTCASES_LL_OUTPUT)

.PHONY: comps runs compll runll cleantests clean

comps: cleantests $(TESTCASES_S_OUTPUT)

runs: cleantests $(TESTCASES_S)

compll: cleantests $(TESTCASES_LL_OUTPUT)

runll: cleantests $(TESTCASES_LL)

cleantests:
	$(RM) $(TESTCASES_DIR)/*.output $(TESTCASES_DIR)/*.ll $(TESTCASES_DIR)/*.s $(TESTCASES_DIR)/*.out

clean: cleantests
	$(RM) *.o *.out lex.yy.c y.tab.c

$(TESTCASES_DIR)/%.s.output: testfmj.out
	@echo COMPILE $*
	@-./$< $(patsubst %.s.output, %.s, $@) < $(patsubst %.s.output, %.fmj, $@) > $@

$(TESTCASES_DIR)/%.s: $(TESTCASES_DIR)/%.s.output $(TESTCASES_DIR)/libsysy.s
	@echo EXECUTE $*
	-$(ARMCC) -mcpu=cortex-a72 $@ $(word 2, $^) --static -o $@.out
	-$(QEMU) -B 0x1000 $@.out; echo $$?

$(TESTCASES_DIR)/%.ll.output: testfmj.out
	@echo COMPILE $*
	@-./$< $(patsubst %.ll.output, %.ll, $@) < $(patsubst %.ll.output, %.fmj, $@) > $@

$(TESTCASES_DIR)/%.ll: $(TESTCASES_DIR)/%.ll.output $(TESTCASES_DIR)/libsysy.ll
	@echo EXECUTE $*
	-$(LLVMLINK) --opaque-pointers $@ $(word 2, $^) -S -o $@.ll
	-$(LLI) -opaque-pointers $@.ll; echo $$?

testfmj.out: testfmj.o lex.yy.o y.tab.o $(SRCS_O)
	$(CC) -g $^ -o $@

lex.yy.o: lex.yy.c y.tab.h
	$(CC) -g -c $< -o $@

lex.yy.c: lexer.lex y.tab.h fdmjast.h util.h
	$(LEX) lexer.lex

y.tab.h: parser.yacc fdmjast.h util.h
	$(YACC) -d parser.yacc

y.tab.o: y.tab.c
	$(CC) -g -c $< -o $@

y.tab.c: parser.yacc fdmjast.h util.h
	$(YACC) -d parser.yacc

armgen.o: armgen.c armgen.h config.h
	$(CC) -g -c $< -o $@

assem.o: assem.c assem.h
	$(CC) -g -c $< -o $@

assemblock.o: assemblock.c assemblock.h
	$(CC) -g -c $< -o $@

bg.o: bg.c bg.h
	$(CC) -g -c $< -o $@

canon.o: canon.c canon.h
	$(CC) -g -c $< -o $@

env.o: env.c env.h
	$(CC) -g -c $< -o $@

fdmjast.o: fdmjast.c fdmjast.h
	$(CC) -g -c $< -o $@

flowgraph.o: flowgraph.c flowgraph.h
	$(CC) -g -c $< -o $@

frame.o: frame.c frame.h
	$(CC) -g -c $< -o $@

graph.o: graph.c graph.h
	$(CC) -g -c $< -o $@

ig.o: ig.c ig.h
	$(CC) -g -c $< -o $@

$(TESTCASES_DIR)/libsysy.s: libsysy.c libsysy.h config.h
	$(ARMCC) -mcpu=cortex-a72 -S $< -o $@

$(TESTCASES_DIR)/libsysy.ll: libsysy.c libsysy.h config.h
	$(CLANG) -S -emit-llvm $< -o $@

liveness.o: liveness.c liveness.h
	$(CC) -g -c $< -o $@

llvmgen.o: llvmgen.c llvmgen.h config.h
	$(CC) -g -c $< -o $@

pr_linearized.o: pr_linearized.c pr_linearized.h
	$(CC) -g -c $< -o $@

pr_tree_readable.o: pr_tree_readable.c pr_tree_readable.h
	$(CC) -g -c $< -o $@

printast.o: printast.c printast.h
	$(CC) -g -c $< -o $@

printtreep.o: printtreep.c printtreep.h
	$(CC) -g -c $< -o $@

regalloc.o: regalloc.c regalloc.h config.h
	$(CC) -g -c $< -o $@

semant.o: semant.c semant.h
	$(CC) -g -c $< -o $@

ssa.o: ssa.c ssa.h config.h
	$(CC) -g -c $< -o $@

symbol.o: symbol.c symbol.h
	$(CC) -g -c $< -o $@

table.o: table.c table.h
	$(CC) -g -c -w $< -o $@

temp.o: temp.c temp.h
	$(CC) -g -c $< -o $@

testast.o: testast.c
	$(CC) -g -c $< -o $@

testfmj.o: testfmj.c y.tab.h config.h
	$(CC) -g -c $< -o $@

translate.o: translate.c translate.h config.h
	$(CC) -g -c $< -o $@

treep.o: treep.c treep.h
	$(CC) -g -c $< -o $@

types.o: types.c types.h
	$(CC) -g -c $< -o $@

util.o: util.c util.h
	$(CC) -g -c $< -o $@
