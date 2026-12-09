#include <stdio.h>
#include <string.h>
#include "assemblock.h"
#include "bg.h"
#include "canon.h"
#include "fdmjast.h"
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

A_prog root;

extern int yyparse();

int main(int argc, const char * argv[]) {
  if (argc != 2) {
    fprintf(stdout, "Usage: %s FDMJSourceFile\n", argv[0]);
    return 1;
  }

  // output filename
  string file_ll = checked_malloc(IR_MAXLEN);
  sprintf(file_ll, "%s", argv[1]);
  string file_ast = checked_malloc(IR_MAXLEN);
  sprintf(file_ast, "%s.1.ast", file_ll);
  string file_irp = checked_malloc(IR_MAXLEN);
  sprintf(file_irp, "%s.2.irp", file_ll);
  string file_stm = checked_malloc(IR_MAXLEN);
  sprintf(file_stm, "%s.3.stm", file_ll);
  string file_liv = checked_malloc(IR_MAXLEN);
  sprintf(file_liv, "%s.4.liv", file_ll);

  // lex & parse
  yyparse();
  assert(root);
  freopen(file_ast, "a", stdout);
  fprintf(stdout, "------Source fmj file------\n");
  printA_Prog(stdout, root);
  fprintf(stdout, "\n\n");
  fflush(stdout);
  fclose(stdout);

  // type checking & translate
  T_funcDeclList fdl = transA_Prog(stdout, root, 8);

  while (fdl) {
    T_stm s = fdl->head->stm;
    freopen(file_irp, "a", stdout);
    fprintf(stdout, "------Original IR Tree------\n");
    printFuncDeclList(stdout, T_FuncDeclList(fdl->head, NULL));
    fprintf(stdout, "\n\n");
    fflush(stdout);
    fclose(stdout);

    // canonicalize
    T_stmList sl = C_linearize(s);
    freopen(file_stm, "a", stdout);
    fprintf(stdout, "------Linearized IR Tree------\n");
    printStmList_linearized(stdout, sl, 0);
    fprintf(stdout, "\n\n");
    fflush(stdout);
    fclose(stdout);
    struct C_block b = C_basicBlocks(sl);
    freopen(file_stm, "a", stdout);
    fprintf(stdout, "------Basic Blocks------\n");
    for (C_stmListList sll = b.stmLists; sll; sll = sll->tail) {
      fprintf(stdout, "For Label=%s\n", S_name(sll->head->head->u.LABEL));
      printStmList_linearized(stdout, sll->head, 0);
    }
    fprintf(stdout, "\n\n");
    fflush(stdout);
    fclose(stdout);
    sl = C_traceSchedule(b);
    freopen(file_stm, "a", stdout);
    fprintf(stdout, "------Canonical IR Tree------\n");
    printStmList_linearized(stdout, sl, 0);
    fprintf(stdout, "\n\n");
    fflush(stdout);
    fclose(stdout);
    // back to basic blocks for instruction selection
    b = C_basicBlocks(sl);

    // llvm instruction selection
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
    freopen(file_liv, "a", stdout);
    fprintf(stdout, "------Basic Block Graph------\n");
    Show_bg(stdout, bg);
    fprintf(stdout, "\n\n");
    fflush(stdout);
    fclose(stdout);
    bodybl = ssa(fdl->head->args, bg);

    // put method ils together
    AS_instrList il = AS_traceSchedule(bodybl, prologil, epilogil, FALSE);

    // liveness analysis
    // control flow analysis
    G_graph fg = FG_AssemFlowGraph(il);
    freopen(file_liv, "a", stdout);
    fprintf(stdout, "------Flow Graph------\n");
    G_show(stdout, G_nodes(fg), (void*)FG_show);
    fflush(stdout);
    fclose(stdout);
    // data flow analysis
    G_nodeList lg = Liveness(G_nodes(fg));
    freopen(file_liv, "a", stdout);
    fprintf(stdout, "------Liveness Graph------\n");
    Show_Liveness(stdout, lg);
    fflush(stdout);
    fclose(stdout);
    G_nodeList ig = Create_ig(lg);
    freopen(file_liv, "a", stdout);
    fprintf(stdout, "------Interference Graph------\n");
    Show_ig(stdout, ig);
    fflush(stdout);
    fclose(stdout);

    // generate .ll file
    freopen(file_ll, "a", stdout);
    AS_printInstrList(stdout, il, Temp_name());
    fclose(stdout);
    
    fdl = fdl->tail;
  }

  freopen(file_ll, "a", stdout);
  fprintf(stdout, "declare ptr @malloc(i64)\n");
  fprintf(stdout, "declare i64 @getint()\n");
  fprintf(stdout, "declare i64 @getch()\n");
  fprintf(stdout, "declare i64 @getarray(ptr)\n");
  fprintf(stdout, "declare void @putint(i64)\n");
  fprintf(stdout, "declare void @putch(i64)\n");
  fprintf(stdout, "declare void @putarray(i64, ptr)\n");
  fprintf(stdout, "declare void @starttime()\n");
  fprintf(stdout, "declare void @stoptime()\n");
  fclose(stdout);

  return 0;
}
