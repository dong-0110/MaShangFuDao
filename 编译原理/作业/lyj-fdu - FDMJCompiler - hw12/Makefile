.PHONY: compile runall run cleantests clean

TESTCASE_DIR := tests
TESTCASES_C = $(wildcard $(TESTCASE_DIR)/*.c)
TESTCASES_FMJ = $(wildcard $(TESTCASE_DIR)/*.fmj)
TESTCASES_OUTPUT = $(patsubst $(TESTCASE_DIR)/%.fmj, $(TESTCASE_DIR)/%.output, $(TESTCASES_FMJ))
TESTCASES_LL = $(patsubst $(TESTCASE_DIR)/%.fmj, $(TESTCASE_DIR)/%.ll, $(TESTCASES_FMJ))
SRCS_O = armgen.o assem.o assemblock.o bg.o canon.o env.o fdmjast.o flowgraph.o frame.o graph.o \
		 ig.o liveness.o llvmgen.o pr_linearized.o pr_tree_readable.o printast.o printtreep.o \
		 semant.o ssa.o symbol.o table.o temp.o translate.o treep.o types.o util.o
RUNNABLE_LL = $(TESTCASE_DIR)/mctest04.ll

CC = @gcc
RM = @rm -f
LEX = @lex
YACC = @yacc
CLANG = @clang-14
LLVMLINK = llvm-link-14
LLI = lli-14

compile: cleantests $(TESTCASES_OUTPUT)

runall: cleantests $(TESTCASES_LL)

run: cleantests $(RUNNABLE_LL)

cleantests:
	$(RM) $(TESTCASE_DIR)/*.output $(TESTCASE_DIR)/*.ll $(TESTCASE_DIR)/*.s 

clean: cleantests
	$(RM) *.o *.out lex.yy.c y.tab.c

$(TESTCASE_DIR)/%.output: testfmj.out
	@echo COMPILE $*
# @-./$< $(patsubst %.output, %.ll, $@) < $(patsubst %.output, %.fmj, $@) > $@
	@-./$< $(patsubst %.output, %.s, $@) < $(patsubst %.output, %.fmj, $@) > $@

$(TESTCASE_DIR)/%.ll: $(TESTCASE_DIR)/%.output $(TESTCASE_DIR)/libsysy.ll
	@echo EXECUTE $*
	@-$(LLVMLINK) --opaque-pointers $@ $(word 2, $^) -S -o $@.ll
	@-$(LLI) -opaque-pointers $@.ll; echo $$?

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

armgen.o: armgen.c armgen.h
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

$(TESTCASE_DIR)/libsysy.ll: libsysy.c libsysy.o
	$(CLANG) -S -emit-llvm $< -o $@

liveness.o: liveness.c liveness.h
	$(CC) -g -c $< -o $@

llvmgen.o: llvmgen.c llvmgen.h
	$(CC) -g -c $< -o $@

pr_linearized.o: pr_linearized.c pr_linearized.h
	$(CC) -g -c $< -o $@

pr_tree_readable.o: pr_tree_readable.c pr_tree_readable.h
	$(CC) -g -c $< -o $@

printast.o: printast.c printast.h
	$(CC) -g -c $< -o $@

printtreep.o: printtreep.c printtreep.h
	$(CC) -g -c $< -o $@

semant.o: semant.c semant.h
	$(CC) -g -c $< -o $@

ssa.o: ssa.c ssa.h
	$(CC) -g -c $< -o $@

symbol.o: symbol.c symbol.h
	$(CC) -g -c $< -o $@

table.o: table.c table.h
	$(CC) -g -c -w $< -o $@

temp.o: temp.c temp.h
	$(CC) -g -c $< -o $@

testast.o: testast.c
	$(CC) -g -c $< -o $@

testfmj.o: testfmj.c y.tab.h
	$(CC) -g -c $< -o $@

translate.o: translate.c translate.h
	$(CC) -g -c $< -o $@

treep.o: treep.c treep.h
	$(CC) -g -c $< -o $@

types.o: types.c types.h
	$(CC) -g -c $< -o $@

util.o: util.c util.h
	$(CC) -g -c $< -o $@
