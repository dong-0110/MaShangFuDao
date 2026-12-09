#include <stdio.h>
#include "util.h"
#include "fdmjast.h"
#include "semant.h"
#include "y.tab.h"

A_prog root;

extern int yyparse();

int main(int argc, const char * argv[]) {
	yyparse();
	assert(root);
	transA_Prog(stdout, root);
	return 0;
}
