%{

#include <stdlib.h>

#include "util.h"
#include "printast.h"
#include "y.tab.h"

int c;
int line = 1;
int pos = 0;

%}

%s COMMENT1 COMMENT2

punctuation [-(){};=+*/]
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
<INITIAL>" " {
    pos += 1;
}
<INITIAL>\r {}
<INITIAL>\n {
    line += 1;
    pos = 0;
}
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
<COMMENT1>\r {}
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
<COMMENT2>\r {}
<COMMENT2>. {
    pos += 1;
}

%%
