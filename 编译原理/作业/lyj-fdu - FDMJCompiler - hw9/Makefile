.PHONY: testfmj testast clean

TESTCASE_DIR := tests
TESTCASES_C = $(wildcard $(TESTCASE_DIR)/*.c)
TESTCASES_FMJ = $(wildcard $(TESTCASE_DIR)/*.fmj)
SRCS_O = canon.o env.o fdmjast.o pr_linearized.o pr_tree_readable.o printtreep.o semant.o symbol.o table.o temp.o translate.o treep.o types.o util.o

CC = @gcc
RM = @rm -f
LEX = @lex
YACC = @yacc

testfmj: $(patsubst $(TESTCASE_DIR)/%.fmj, $(TESTCASE_DIR)/%.testfmj.output, $(TESTCASES_FMJ))

$(TESTCASE_DIR)/%.testfmj.output: testfmj.out
	@echo TEST $*
	@-./$< < $(patsubst %.testfmj.output, %.fmj, $@) > $@
	@echo

testfmj.out: testfmj.o lex.yy.o y.tab.o $(SRCS_O)
	${CC} -g $^ -o $@

testast: $(patsubst $(TESTCASE_DIR)/%.c, $(TESTCASE_DIR)/%.testast.output, $(TESTCASES_C))

$(TESTCASE_DIR)/%.testast.output: $(TESTCASE_DIR)/%.testast.out
	@echo TEST $*
	@-./$< > $@
	@echo

$(TESTCASE_DIR)/%.testast.out: testast.o $(TESTCASE_DIR)/%.o $(SRCS_O)
	${CC} -g $^ -o $@

$(TESTCASE_DIR)/%.o: $(TESTCASE_DIR)/%.c prog1.h
	${CC} -g -c $< -o $@

lex.yy.o: lex.yy.c y.tab.h
	${CC} -g -c $< -o $@

lex.yy.c: lexer.lex y.tab.h fdmjast.h util.h
	${LEX} lexer.lex

y.tab.h: parser.yacc fdmjast.h util.h
	${YACC} -d parser.yacc

y.tab.o: y.tab.c
	${CC} -g -c $< -o $@

y.tab.c: parser.yacc fdmjast.h util.h
	${YACC} -d parser.yacc

canon.o: canon.c canon.h
	${CC} -g -c $< -o $@

env.o: env.c env.h
	${CC} -g -c $< -o $@

fdmjast.o: fdmjast.c fdmjast.h
	${CC} -g -c $< -o $@

pr_linearized.o: pr_linearized.c pr_linearized.h
	${CC} -g -c $< -o $@

pr_tree_readable.o: pr_tree_readable.c pr_tree_readable.h
	${CC} -g -c $< -o $@

printtreep.o: printtreep.c printtreep.h
	${CC} -g -c $< -o $@

semant.o: semant.c semant.h
	${CC} -g -c $< -o $@

symbol.o: symbol.c symbol.h
	${CC} -g -c $< -o $@

table.o: table.c table.h
	${CC} -g -c -w $< -o $@

temp.o: temp.c temp.h
	${CC} -g -c $< -o $@

testast.o: testast.c
	${CC} -g -c $< -o $@

testfmj.o: testfmj.c y.tab.h
	${CC} -g -c $< -o $@

translate.o: translate.c translate.h
	${CC} -g -c $< -o $@

treep.o: treep.c treep.h
	${CC} -g -c $< -o $@

types.o: types.c types.h
	${CC} -g -c $< -o $@

util.o: util.c util.h
	${CC} -g -c $< -o $@

clean:
	${RM} *.o *.out lex.yy.c y.tab.c y.tab.h
	${RM} $(TESTCASE_DIR)/*.o $(TESTCASE_DIR)/*.out $(TESTCASE_DIR)/*.output
