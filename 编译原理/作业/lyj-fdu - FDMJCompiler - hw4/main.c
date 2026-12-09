#include <stdio.h>
#include "util.h"
#include "fdmjast.h"
#include "printast.h"
#include "y.tab.h"

A_prog root;

extern int yyparse();

int main(int argc, const char * argv[]) {
	// lex and parse FDMJ-SLP to AST
	yyparse();

	// print AST to SLP
	if (root == NULL) {
		printf("parse error!\n");
	} else {
		printA_Prog(stdout, root);
	}

	return 0;
}
