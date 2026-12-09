TESTCASE_DIR := tests-lab5
TESTCASES_C = $(wildcard $(TESTCASE_DIR)/*.c)
TESTCASES_FMJ = $(wildcard $(TESTCASE_DIR)/*.fmj)

CC = @gcc
RM = @rm -f
LEX = @lex
YACC = @yacc

.PHONY: checkast checkfmj clean

checkast: $(patsubst $(TESTCASE_DIR)/%.c, $(TESTCASE_DIR)/%.checkast.output, $(TESTCASES_C))

$(TESTCASE_DIR)/%.checkast.output: $(TESTCASE_DIR)/%.checkast.out
	@echo TEST $*
	@-./$< > $@
	@echo

$(TESTCASE_DIR)/%.checkast.out: checkast.o $(TESTCASE_DIR)/%.o semant.o env.o types.o symbol.o table.o fdmjast.o util.o
	${CC} -g $^ -o $@

checkast.o: checkast.c
	${CC} -g -c $< -o $@

$(TESTCASE_DIR)/%.o: $(TESTCASE_DIR)/%.c prog1.h
	${CC} -g -c $< -o $@

checkfmj: $(patsubst $(TESTCASE_DIR)/%.fmj, $(TESTCASE_DIR)/%.checkfmj.output, $(TESTCASES_FMJ))

$(TESTCASE_DIR)/%.checkfmj.output: checkfmj.out
	@echo TEST $*
	@-./$< < $(patsubst %.checkfmj.output, %.fmj, $@) > $@
	@echo

checkfmj.out: checkfmj.o lex.yy.o y.tab.o semant.o env.o types.o symbol.o table.o fdmjast.o util.o
	${CC} -g $^ -o $@

checkfmj.o: checkfmj.c y.tab.h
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

semant.o: semant.c semant.h
	${CC} -g -c $< -o $@

env.o: env.c env.h
	${CC} -g -c $< -o $@

types.o: types.c types.h
	${CC} -g -c $< -o $@

symbol.o: symbol.c symbol.h
	${CC} -g -c $< -o $@

table.o: table.c table.h
	${CC} -g -c -w $< -o $@

fdmjast.o: fdmjast.c fdmjast.h
	${CC} -g -c $< -o $@

util.o: util.c util.h
	${CC} -g -c $< -o $@

clean:
	${RM} *.o *.out lex.yy.c y.tab.c y.tab.h
	${RM} $(TESTCASE_DIR)/*.o $(TESTCASE_DIR)/*.out $(TESTCASE_DIR)/*.output
