#ifndef PRINTTREE_H
#define PRINTTREE_H
/* function prototype from printtree.c */
#include "treep.h"

void printStmList (FILE*, T_stmList, int);
void printFuncDeclList(FILE*, T_funcDeclList);
void printFuncDecl(FILE*, T_funcDecl);

#endif
