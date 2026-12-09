#ifndef PR_TREE_READABLE_H
#define PR_TREE_READABLE_H
/* function prototype from printtree.c */
#include "treep.h"

void printStmList_readable (FILE*, T_stmList, int);
void printFuncDeclList_readable(FILE*, T_funcDeclList);
void printFuncDecl_readable(FILE*, T_funcDecl);

#endif
