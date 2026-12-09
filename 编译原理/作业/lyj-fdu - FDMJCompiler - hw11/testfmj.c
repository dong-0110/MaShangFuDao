#include <stdio.h>
#include <string.h>
#include "assemblock.h"
#include "bg.h"
#include "canon.h"
#include "fdmjast.h"
#include "flowgraph.h"
#include "graph.h"
#include "ig.h"
#include "llvmgen.h"
#include "pr_linearized.h"
#include "printast.h"
#include "printtreep.h"
#include "semant.h"
#include "ssa.h"
#include "util.h"
#include "y.tab.h"

/* env */

#define LLVM
// #undef LLVM

#define ARM
#undef ARM

/* debug */

#define PARSE_DEBUG
#undef PARSE_DEBUG

#define TRANSLATE_DEBUG
#undef TRANSLATE_DEBUG

#define CANONICALIZE_DEBUG
// #undef CANONICALIZE_DEBUG

#define LIVENESS_DEBUG
#undef LIVENESS_DEBUG

void show(AS_instr ins) {
    FG_Showinfo(stdout, ins, Temp_name());
}

A_prog root;

extern int yyparse();

int main(int argc, const char * argv[]) {
#ifdef LLVM
	FILE *llvm_fout = fopen(argv[1], "w");
#endif
	
	// lex & parse
	yyparse();
	assert(root);
#ifdef PARSE_DEBUG
	fprintf(stdout, "------Source fmj file------\n");
	printA_Prog(stdout, root);
	fprintf(stdout, "\n\n");
#endif

	// type checking & translate
	T_funcDeclList fdl = transA_Prog(stdout, root);

	while (fdl) {
		T_stm s = fdl->head->stm;
#ifdef TRANSLATE_DEBUG
		fprintf(stdout, "------Original IR Tree------\n");
		printFuncDeclList(stdout, T_FuncDeclList(fdl->head, NULL));
    	fprintf(stdout, "\n\n");
		fflush(stdout);
#endif

		// canonicalize
		T_stmList sl = C_linearize(s);
#ifdef CANONICALIZE_DEBUG
		fprintf(stdout, "------Linearized IR Tree------\n");
		printStmList_linearized(stdout, sl, 0);
		fprintf(stdout, "\n\n");
		fflush(stdout);
#endif
		struct C_block b = C_basicBlocks(sl);
#ifdef CANONICALIZE_DEBUG
		fprintf(stdout, "------Basic Blocks------\n");
		for (C_stmListList sll = b.stmLists; sll; sll = sll->tail) {
			fprintf(stdout, "For Label=%s\n", S_name(sll->head->head->u.LABEL));
			printStmList_linearized(stdout, sll->head, 0);
		}
		fprintf(stdout, "\n\n");
#endif

#ifdef LLVM
		// LLVM instruction selection
		AS_blockList bodybl = NULL;
		for (C_stmListList sll = b.stmLists; sll; sll = sll->tail) {
			AS_instrList bil = llvmbody(sll->head);
			AS_blockList bbl = AS_BlockList(AS_Block(bil), NULL);
			bodybl = AS_BlockSplice(bodybl, bbl);
		}
		if (bodybl && bodybl->head && bodybl->head->label) {
			AS_instrList bil = llvmbodybeg(bodybl->head->label);
			AS_blockList bbl = AS_BlockList(AS_Block(bil), NULL);
			bodybl = AS_BlockSplice(bbl, bodybl);
		}

		// SSA
		G_nodeList bg = Create_bg(bodybl); // CFG
		bodybl = ssa(fdl->head->args, bg);

		// continue canonicalize... (basic block trace)
		AS_instrList prologil = llvmprolog(fdl->head->name, fdl->head->args);
		AS_instrList epilogil = llvmepilog(b.label);
		AS_instrList il = AS_traceSchedule(bodybl, prologil, epilogil, FALSE);

		// generate .ll file
		AS_printInstrList(llvm_fout, il, Temp_name());
#endif

#ifdef ARM
		// continue canonicalize... (basic block trace)
		sl = C_traceSchedule(b);
#ifdef CANONICALIZE_DEBUG
		fprintf(stdout, "------Canonical IR Tree------\n");
		printStmList_linearized(stdout, sl, 0);
    	fprintf(stdout, "\n\n");
		fflush(stdout);
#endif

		// TODO: arm instruction selection

		// control flow analysis
		G_graph fg = FG_AssemFlowGraph(il);
#ifdef LIVENESS_DEBUG
		fprintf(stdout, "------Flow Graph------\n");
		G_show(stdout, G_nodes(fg), (void*)show);
    	fprintf(stdout, "\n\n");
		fflush(stdout);
#endif

		// data flow analysis
		G_nodeList lg = Liveness(G_nodes(fg));
#ifdef LIVENESS_DEBUG
		fprintf(stdout, "------Liveness Graph------\n");
		Show_Liveness(stdout, lg);
    	fprintf(stdout, "\n\n");
		fflush(stdout);
#endif
		G_nodeList ig = Create_ig(lg);
#ifdef LIVENESS_DEBUG
		fprintf(stdout, "------Interference Graph------\n");
		Show_ig(stdout, ig);
    	fprintf(stdout, "\n\n");
		fflush(stdout);
#endif

		// TODO: register allocation
#endif

		fdl = fdl->tail;
	}

#ifdef LLVM
	fprintf(llvm_fout, "declare ptr @malloc(i64)\n");
	fprintf(llvm_fout, "declare i64 @getint()\n");
	fprintf(llvm_fout, "declare i64 @getch()\n");
	fprintf(llvm_fout, "declare i64 @getarray(ptr)\n");
	fprintf(llvm_fout, "declare void @putint(i64)\n");
	fprintf(llvm_fout, "declare void @putch(i64)\n");
	fprintf(llvm_fout, "declare void @putarray(i64, ptr)\n");
	fprintf(llvm_fout, "declare void @starttime()\n");
	fprintf(llvm_fout, "declare void @stoptime()\n");
	fclose(llvm_fout);
#endif

	return 0;
}
