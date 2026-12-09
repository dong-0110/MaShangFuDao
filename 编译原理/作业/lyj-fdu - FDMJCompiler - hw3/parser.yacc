%{

#include <stdio.h>

#include "util.h"
#include "fdmjast.h"

extern int yylex();
extern void yyerror(char*);
extern int  yywrap();

// extern int yydebug = 1;

extern A_prog root;

%}

// yylval
%union {
	A_pos pos;
	A_prog prog;
	A_mainMethod mainMethod;
	A_stmList stmList;
	A_stm stm;
	A_exp exp;
}

// termianl symbols
%token<pos> PUBLIC INT MAIN PUTINT PUTCH '-' '(' ')' '{' '}' ';' '=' '+' '*' '/'
%token<exp> ID NUM

// non-termianl symbols
%type<prog> PROG
%type<mainMethod> MAINMETHOD
%type<stmList> STMLIST
%type<stm> STM
%type<exp> EXP

// start symbol
%start PROG

// precedence
%left '+' '-'
%left '*' '/'
%right UMINUS

%%
PROG: MAINMETHOD
	{
		root = A_Prog(A_Pos($1->pos->line, $1->pos->pos), $1, NULL);
		$$ = root;
	}
	;
MAINMETHOD: PUBLIC INT MAIN '(' ')' '{' STMLIST '}'
	{
		$$ = A_MainMethod($1, NULL, $7);
	}
	;
STMLIST: /* empty */
	{
		$$ = NULL;
	}
	|
	STM STMLIST
	{
		$$ = A_StmList($1, $2);
	}
	;
STM: ID '=' EXP ';'
	{
		$$ = A_AssignStm(A_Pos($1->pos->line, $1->pos->pos), $1, NULL, $3);
	}
	|
	PUTINT '(' EXP ')' ';'
	{
		$$ = A_Putint($1, $3);
	}
	|
	PUTCH '(' EXP ')' ';'
	{
		$$ = A_Putch($1, $3);
	}
	;
EXP: EXP '+' EXP
	{
		$$ = A_OpExp(A_Pos($1->pos->line, $1->pos->pos), $1, A_plus, $3);
	}
	|
	EXP '-' EXP
	{
		$$ = A_OpExp(A_Pos($1->pos->line, $1->pos->pos), $1, A_minus, $3);
	}
	|
	EXP '*' EXP
	{
		$$ = A_OpExp(A_Pos($1->pos->line, $1->pos->pos), $1, A_times, $3);
	}
	|
	EXP '/' EXP
	{
		$$ = A_OpExp(A_Pos($1->pos->line, $1->pos->pos), $1, A_div, $3);
	}
	|
	NUM
	{
		$$ = $1;
	}
	|
	ID
	{
		$$ = $1;
	}
	|
	'-' EXP %prec UMINUS
	{
		$$ = A_MinusExp($1, $2);
	}
	|
	'(' EXP ')'
	{
		$2->pos = $1;
		$$ = $2;
	}
	|
	'(' '{' STMLIST '}' EXP ')'
	{
		$$ = A_EscExp($1, $3, $5);
	}
	;
%%

void yyerror(char *s) {
  fprintf(stderr, "%s\n",s);
}

int yywrap() {
  return(1);
}
