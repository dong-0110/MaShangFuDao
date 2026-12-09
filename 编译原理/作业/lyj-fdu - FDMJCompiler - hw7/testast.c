#include <stdio.h>
#include "fdmjast.h"
#include "pr_tree_readable.h"
#include "prog1.h"
#include "semant.h"
#include "util.h"

int main(int argc, const char * argv[]) {
    A_prog root = prog1();
    assert(root);
    T_funcDeclList fdl = transA_Prog(stdout, root);
    printFuncDeclList(stdout, fdl);
    return 0;
}
