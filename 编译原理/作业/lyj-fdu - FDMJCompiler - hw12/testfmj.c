#include <stdio.h>
#include <string.h>
#include "armgen.h"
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
#undef LLVM

#define ARM
// #undef ARM

/* debug */

#define PARSE_DEBUG
#undef PARSE_DEBUG

#define TRANSLATE_DEBUG
#undef TRANSLATE_DEBUG

#define CANONICALIZE_DEBUG
// #undef CANONICALIZE_DEBUG

#define LIVENESS_DEBUG
// #undef LIVENESS_DEBUG

#define JUST_SHOW_IT
// #undef JUST_SHOW_IT

void show(AS_instr ins) {
    FG_Showinfo(stdout, ins, Temp_name());
}

A_prog root;

extern int yyparse();

int main(int argc, const char * argv[]) {
#ifdef LLVM
	FILE *llvm_fout = fopen(argv[1], "w");
#endif
	
#ifdef ARM
	FILE *arm_fout = fopen(argv[1], "w");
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
		fflush(stdout);
#endif
		sl = C_traceSchedule(b);
#ifdef CANONICALIZE_DEBUG
		fprintf(stdout, "------Canonical IR Tree------\n");
		printStmList_linearized(stdout, sl, 0);
    	fprintf(stdout, "\n\n");
		fflush(stdout);
#endif
		// back to basic blocks for instruction selection
		b = C_basicBlocks(sl);

#ifdef LLVM
		// LLVM instruction selection
		AS_instrList prologil = llvmprolog(fdl->head->name, fdl->head->args);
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
		AS_instrList epilogil = llvmepilog(b.label);

		// SSA
		G_nodeList bg = Create_bg(bodybl); // CFG
		bodybl = ssa(fdl->head->args, bg);

		// put method ils together
		AS_instrList il = AS_traceSchedule(bodybl, prologil, epilogil, FALSE);

		// generate .ll file
		AS_printInstrList(llvm_fout, il, Temp_name());
#endif

#ifdef ARM
		// ARM instruction selection
		AS_instrList prologil = armprolog(fdl->head->name, fdl->head->args);
		AS_blockList bodybl = NULL;
		for (C_stmListList sll = b.stmLists; sll; sll = sll->tail) {
			AS_instrList bil = armbody(sll->head);
			AS_blockList bbl = AS_BlockList(AS_Block(bil), NULL);
			bodybl = AS_BlockSplice(bodybl, bbl);
		}
		AS_instrList epilogil = armepilog(b.label);

		// no SSA here, but just have a look at CFG and remove dead codes
		G_nodeList bg = Create_bg(bodybl);
#ifdef JUST_SHOW_IT
		fprintf(stdout, "------Basic Block Graph------\n");
		Show_bg(stdout, bg);
		fprintf(stdout, "\n\n");
		fflush(stdout);
#endif

		// put method ils together
		AS_instrList il = AS_traceSchedule(bodybl, prologil, epilogil, TRUE);
#ifdef JUST_SHOW_IT
		fprintf(stdout, "------Original ARM assem------\n");
		AS_printInstrList(stdout, il, Temp_name());
		fprintf(stdout, "\n\n");
		fflush(stdout);
#endif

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
		
		// generate .s file
		AS_printInstrList(arm_fout, il, Temp_name());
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

#ifdef ARM
	fprintf(arm_fout, ".global malloc\n");
	fprintf(arm_fout, ".global getint\n");
	fprintf(arm_fout, ".global getch\n");
	fprintf(arm_fout, ".global getarray\n");
	fprintf(arm_fout, ".global putint\n");
	fprintf(arm_fout, ".global putch\n");
	fprintf(arm_fout, ".global putarray\n");
	fprintf(arm_fout, ".global starttime\n");
	fprintf(arm_fout, ".global stoptime\n");
	fclose(arm_fout);
#endif

	return 0;
}
