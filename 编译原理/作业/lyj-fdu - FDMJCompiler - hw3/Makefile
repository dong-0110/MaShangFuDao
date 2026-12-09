TESTCASE_DIR := tests
TESTCASES = $(wildcard $(TESTCASE_DIR)/*.fdmj)
OUTPUTS = $(patsubst $(TESTCASE_DIR)/%.fdmj, $(TESTCASE_DIR)/%.output, $(TESTCASES))
REOUTPUTS = $(patsubst $(TESTCASE_DIR)/%.fdmj, $(TESTCASE_DIR)/%.re.output, $(TESTCASES))

.PHONY: test debug clean

test: $(REOUTPUTS) $(OUTPUTS)

$(TESTCASE_DIR)/%.re.output: main.out $(TESTCASE_DIR)/%.output
	@./$< < $(word 2, $^) > $@
	@diff $@ $(word 2, $^)
	@echo PASS $*
	@echo

$(TESTCASE_DIR)/%.output: main.out
	@echo TEST $*
	@./$< < $(patsubst %.output, %.fdmj, $@) > $@

main.out: main.o lex.yy.o y.tab.o printast.o fdmjast.o util.o
	@cc -g $^ -o $@

lex.yy.o: lex.yy.c y.tab.h
	@cc -g -c lex.yy.c

lex.yy.c: lexer.lex y.tab.h fdmjast.h util.h
	@lex lexer.lex

y.tab.h: parser.yacc fdmjast.h util.h
	@yacc -d parser.yacc

y.tab.o: y.tab.c
	@cc -g -c y.tab.c

y.tab.c: parser.yacc fdmjast.h util.h
	@yacc -d parser.yacc

main.o: main.c y.tab.h printast.h fdmjast.h util.h
	@cc -g -c main.c -o $@

printast.o: printast.c printast.h fdmjast.h util.h
	@cc -g -c printast.c

fdmjast.o: fdmjast.c fdmjast.h util.h
	@cc -g -c fdmjast.c

util.o: util.c util.h
	@cc -g -c util.c

debug: y.output

y.output: parser.yacc
	yacc -v parser.yacc

clean: 
	@rm -f lex.yy.c y.tab.c y.tab.h *.o *.out *.output
	@rm -f $(TESTCASE_DIR)/*.output

info:
	@echo $(TESTCASES)
	@echo $(OUTPUTS)
