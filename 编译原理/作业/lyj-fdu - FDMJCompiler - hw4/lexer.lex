%{

#include <stdlib.h>

#include "util.h"
#include "fdmjast.h"
#include "y.tab.h"

int c;
int line = 1;
int pos = 0;

%}

%s COMMENT1 COMMENT2

punctuation [()\[\]{}=,;.!]
integer     [1-9][0-9]*|0
id          [a-z_A-Z][a-z_A-Z0-9]*

%%

<INITIAL>"//" {
    pos += 2;
    BEGIN COMMENT1;
}
<INITIAL>"/*" {
    pos += 2;
    BEGIN COMMENT2;
}
<INITIAL>" "|\t {
    pos += 1;
}
<INITIAL>\n {
    line += 1;
    pos = 0;
}
<INITIAL>\r {}
<INITIAL>"public" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return PUBLIC;
}
<INITIAL>"int" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return INT;
}
<INITIAL>"main" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return MAIN;
}
<INITIAL>"extends" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return EXTENDS;
}
<INITIAL>"class" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return CLASS;
}
<INITIAL>"if" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return IF;
}
<INITIAL>"else" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return ELSE;
}
<INITIAL>"while" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return WHILE;
}
<INITIAL>"continue" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return CONTINUE;
}
<INITIAL>"break" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return BREAK;
}
<INITIAL>"return" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return RETURN;
}
<INITIAL>"putint" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return PUTINT;
}
<INITIAL>"putch" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return PUTCH;
}
<INITIAL>"putarray" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return PUTARRAY;
}
<INITIAL>"starttime" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return STARTTIME;
}
<INITIAL>"stoptime" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return STOPTIME;
}
<INITIAL>"true" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return T;
}
<INITIAL>"false" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return F;
}
<INITIAL>"length" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return LENGTH;
}
<INITIAL>"this" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return THIS;
}
<INITIAL>"new" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return NEW;
}
<INITIAL>"getint" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return GETINT;
}
<INITIAL>"getch" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return GETCH;
}
<INITIAL>"getarray" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return GETARRAY;
}
<INITIAL>"+" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return ADD;
}
<INITIAL>"-" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return MINUS;
}
<INITIAL>"*" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return TIMES;
}
<INITIAL>"/" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return DIV;
}
<INITIAL>"||" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return OR;
}
<INITIAL>"&&" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return AND;
}
<INITIAL>"<" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return LT;
}
<INITIAL>"<=" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return LE;
}
<INITIAL>">" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return GT;
}
<INITIAL>">=" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return GE;
}
<INITIAL>"==" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return EQ;
}
<INITIAL>"!=" {
    yylval.pos = A_Pos(line, pos);
    pos += yyleng;
    return NE;
}
<INITIAL>{punctuation} {
    yylval.pos = A_Pos(line, pos);
    pos += 1;
    c = yytext[0];
    return c;
}
<INITIAL>{integer} {
    yylval.exp = A_NumConst(A_Pos(line, pos), atoi(yytext));
    pos += yyleng;
    return NUM;
}
<INITIAL>{id} {
    yylval.exp = A_IdExp(A_Pos(line, pos), String(yytext));
    pos += yyleng;
    return ID;
}
<INITIAL>. {
    printf("Illegal input \"%c\"\n", yytext[0]);
}

<COMMENT1>\n {
    line += 1;
    pos = 0;
    BEGIN INITIAL;
}
<COMMENT1>. {
    pos += 1;
}

<COMMENT2>"*/" {
    pos += 2;
    BEGIN INITIAL;
}
<COMMENT2>\n {
    line += 1;
    pos = 0;
}
<COMMENT2>. {
    pos += 1;
}

%%
