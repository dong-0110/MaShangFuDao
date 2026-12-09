#include <stdio.h>
#include "fdmjast.h"
#include "pr_tree_readable.h"
#include "semant.h"
#include "util.h"
#include "y.tab.h"

A_prog root;

extern int yyparse();

int main(int argc, const char * argv[]) {
    yyparse();
    assert(root);
    T_funcDeclList fdl = transA_Prog(stdout, root);
    printFuncDeclList(stdout, fdl);
    return 0;
}
