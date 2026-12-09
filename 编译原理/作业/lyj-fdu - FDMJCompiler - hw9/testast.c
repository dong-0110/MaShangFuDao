#include <stdio.h>
#include <string.h>
#include "canon.h"
#include "fdmjast.h"
#include "pr_linearized.h"
#include "pr_tree_readable.h"
#include "printtreep.h"
#include "prog1.h"
#include "semant.h"
#include "util.h"

int main(int argc, const char * argv[]) {
	// AST
    A_prog root = prog1();
    assert(root);
	
	// type checking & translate
	T_funcDeclList fdl = transA_Prog(stdout, root);
	
	// canonicalize
	bool friendly = FALSE;
	if (argc > 1 && strcmp(argv[1], "friendly") == 0)
		friendly = TRUE;
	while (fdl) {
		fprintf(stdout, "Original IR Tree:\n");
		T_stm s = fdl->head->stm;
		if (friendly)
			printFuncDeclList_readable(stdout, T_FuncDeclList(fdl->head, NULL));
		else
			printFuncDeclList(stdout, T_FuncDeclList(fdl->head, NULL));
		
		T_stmList sl = C_linearize(s);
		fprintf(stdout, "\nLinearized IR Tree:\n");
		printStmList_linearized(stdout, sl, 0);
		fprintf(stdout, "\n");
		
		struct C_block c = C_basicBlocks(sl);
		printf("How It's Broken Up:\n");
		for (C_stmListList sList = c.stmLists; sList; sList = sList->tail) {
			fprintf(stdout, "\nFor Label=%s\n", S_name(sList->head->head->u.LABEL));
			printStmList_linearized(stdout, sList->head, 0);
		}
		
		fprintf(stdout, "\n\nThe Final Canonical Tree:\n");
		printStmList_linearized(stdout, C_traceSchedule(c), 0);
		
		fdl = fdl->tail;
	}
	fprintf(stdout, "\n");
	

    return 0;
}
