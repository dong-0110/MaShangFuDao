#ifndef SEMANT_H
#define SEMANT_H

#include <stdio.h>
#include "fdmjast.h"
#include "types.h"

typedef void* Tr_exp;
typedef struct expty_* expty;

struct expty_ {
    Tr_exp exp;
    Ty_ty value, location;
};
expty ExpTy(Tr_exp exp, Ty_ty value, Ty_ty location);

void transA_Prog(FILE *out, A_prog p);
void transA_MainMethod(FILE *out, S_table venv, A_mainMethod main);
void transA_VarDeclList(FILE *out, S_table venv, A_varDeclList vdl);
void transA_VarDecl(FILE *out, S_table venv, A_varDecl vd);
void transA_ClassDeclList(FILE *out, S_table venv, A_classDeclList cdl);
void transA_ClassDecl(FILE *out, S_table venv, A_classDecl cd);
void transA_MethodDeclList(FILE *out, S_table venv, A_methodDeclList mdl);
void transA_MethodDecl(FILE *out, S_table venv, A_methodDecl md);
void transA_FormalList(FILE *out, S_table venv, A_formalList fl);
void transA_Formal(FILE *out, S_table venv, A_formal f);

void transA_StmList(FILE *out, S_table venv, A_stmList sl);
void transA_Stm(FILE *out, S_table venv, A_stm s);
void transA_NestedStm(FILE *out, S_table venv, A_stm s);
void transA_IfStm(FILE *out, S_table venv, A_stm s);
void transA_WhileStm(FILE *out, S_table venv, A_stm s);
void transA_AssignStm(FILE *out, S_table venv, A_stm s);
void transA_ArrayInit(FILE *out, S_table venv, A_stm s);
void transA_CallStm(FILE *out, S_table venv, A_stm s);
void transA_Continue(FILE *out, S_table venv, A_stm s);
void transA_Break(FILE *out, S_table venv, A_stm s);
void transA_Return(FILE *out, S_table venv, A_stm s);
void transA_Putint(FILE *out, S_table venv, A_stm s);
void transA_Putch(FILE *out, S_table venv, A_stm s);
void transA_Putarray(FILE *out, S_table venv, A_stm s);
void transA_Starttime(FILE *out, S_table venv, A_stm s);
void transA_Stoptime(FILE *out, S_table venv, A_stm s);

expty transA_ExpList(FILE *out, S_table venv, A_expList el);
expty transA_Exp(FILE *out, S_table venv, A_exp e);
expty transA_OpExp(FILE *out, S_table venv, A_exp e);
expty transA_ArrayExp(FILE *out, S_table venv, A_exp e);
expty transA_CallExp(FILE *out, S_table venv, A_exp e);
expty transA_ClassVarExp(FILE *out, S_table venv, A_exp e);
expty transA_BoolConst(FILE *out, S_table venv, A_exp e);
expty transA_NumConst(FILE *out, S_table venv, A_exp e);
expty transA_LengthExp(FILE *out, S_table venv, A_exp e);
expty transA_IdExp(FILE *out, S_table venv, A_exp e);
expty transA_ThisExp(FILE *out, S_table venv, A_exp e);
expty transA_NewIntArrExp(FILE *out, S_table venv, A_exp e);
expty transA_NewObjExp(FILE *out, S_table venv, A_exp e);
expty transA_NotExp(FILE *out, S_table venv, A_exp e);
expty transA_MinusExp(FILE *out, S_table venv, A_exp e);
expty transA_EscExp(FILE *out, S_table venv, A_exp e);
expty transA_Getint(FILE *out, S_table venv, A_exp e);
expty transA_Getch(FILE *out, S_table venv, A_exp e);
expty transA_Getarray(FILE *out, S_table venv, A_exp e);

#endif