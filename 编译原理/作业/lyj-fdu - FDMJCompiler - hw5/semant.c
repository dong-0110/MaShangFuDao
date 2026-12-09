#include <stdlib.h>

#include "semant.h"
#include "util.h"
#include "symbol.h"
#include "types.h"
#include "env.h"

expty ExpTy(Tr_exp exp, Ty_ty value, Ty_ty location) {
    expty et = checked_malloc(sizeof(*et));
    et->exp = exp;
    et->value = value;
    et->location = location;
    return et;
}

void trans_error(FILE *out, A_pos pos, string msg) {
    fprintf(out, "(line:%d pos:%d) %s\n", pos->line, pos->pos, msg);
    exit(1);
}

void transA_Prog(FILE *out, A_prog p) {
    S_table venv = S_empty();
    transA_ClassDeclList(out, venv, p->cdl);
    transA_MainMethod(out, venv, p->m);
	return;
}

void transA_MainMethod(FILE *out, S_table venv, A_mainMethod main) {
    if (!main)
        trans_error(out, main->pos, "Missing main method!");
    transA_VarDeclList(out, venv, main->vdl);
    transA_StmList(out, venv, main->sl);
	return;
}

void transA_VarDeclList(FILE *out, S_table venv, A_varDeclList vdl) {
	if (!vdl) return;
    transA_VarDecl(out, venv, vdl->head);
    transA_VarDeclList(out, venv, vdl->tail);
	return;
}

void transA_VarDecl(FILE *out, S_table venv, A_varDecl vd) {
	if (!vd) return;
    E_enventry entry = S_look(venv, S_Symbol(vd->v));
    if (entry && entry->kind == E_varEntry)
        trans_error(out, vd->pos, "Variable redeclared!");
    switch (vd->t->t) {
    case A_idType: {
        trans_error(out, vd->pos, "TODO: type checking with class");
        break;
    }
    case A_intType: {
        if (vd->elist) {
            expty et = transA_Exp(out, venv, vd->elist->head);
            if (!et || !et->value || et->value->kind != Ty_int) 
                trans_error(out, vd->pos, "Initialize an integer with what?!");
			if (vd->elist->tail)
                trans_error(out, vd->pos, "Initialize an integer with an array?!");
        }
        S_enter(venv, S_Symbol(vd->v), E_VarEntry(Ty_Int(), Ty_Int()));
        break;
    }
    case A_intArrType: {
        if (vd->elist) {
            expty et = transA_ExpList(out, venv, vd->elist);
            if (!et || !et->value || et->value->kind != Ty_array) 
                trans_error(out, vd->pos, "Initialize an integer with what?!");
        }
        S_enter(venv, S_Symbol(vd->v), E_VarEntry(Ty_Array(Ty_Int()), Ty_Array(Ty_Int())));
        break;
    }
    default:
        trans_error(out, vd->pos, "Unknown type kind!");
        break;
    }
    return;
}

void transA_ClassDeclList(FILE *out, S_table venv, A_classDeclList cdl) {
	if (!cdl) return;
	transA_ClassDecl(out, venv, cdl->head);
    transA_ClassDeclList(out, venv, cdl->tail);
	return;
}

void transA_ClassDecl(FILE *out, S_table venv, A_classDecl cd) {
    if (!cd) return;
    trans_error(out, cd->pos, "TODO: type checking with class");
    return;
}

void transA_MethodDeclList(FILE *out, S_table venv, A_methodDeclList mdl) {
	if (!mdl) return;
	transA_MethodDecl(out, venv, mdl->head);
    transA_MethodDeclList(out, venv, mdl->tail);
	return;
}

void transA_MethodDecl(FILE *out, S_table venv, A_methodDecl md) {
	if (!md) return;
    trans_error(out, md->pos, "TODO: type checking with class");
	return;
}

void transA_FormalList(FILE *out, S_table venv, A_formalList fl) {
	if (!fl) return;
	transA_Formal(out, venv, fl->head);
    transA_FormalList(out, venv, fl->tail);
	return;
}

void transA_Formal(FILE *out, S_table venv, A_formal f) {
    if (!f) return;
    trans_error(out, f->pos, "TODO: type checking with class");
    return;
}

void transA_StmList(FILE *out, S_table venv, A_stmList sl) {
    if (!sl) return;
	transA_Stm(out, venv, sl->head);
    transA_StmList(out, venv, sl->tail);
	return;
}

void transA_Stm(FILE *out, S_table venv, A_stm s) {
	if (!s) return;
	switch (s->kind) {
	case A_nestedStm:
		transA_NestedStm(out, venv, s);
		break;
	case A_ifStm:
		transA_IfStm(out, venv, s);
		break;
	case A_whileStm:
		transA_WhileStm(out, venv, s);
		break;
	case A_assignStm:
		transA_AssignStm(out, venv, s);
		break;
	case A_arrayInit:
		transA_ArrayInit(out, venv, s);
		break;
	case A_callStm:
		transA_CallStm(out, venv, s);
		break;
	case A_continue:
		transA_Continue(out, venv, s);
		break;
	case A_break:
		transA_Break(out, venv, s);
		break;
	case A_return:
		transA_Return(out, venv, s);
		break;
	case A_putint:
		transA_Putint(out, venv, s);
		break;
	case A_putarray:
		transA_Putarray(out, venv, s);
		break;
	case A_putch:
		transA_Putch(out, venv, s);
		break;
	case A_starttime:
		transA_Starttime(out, venv, s);
		break;
	case A_stoptime:
		transA_Stoptime(out, venv, s);
		break;
	default:
        trans_error(out, s->pos, "Unknown statement kind!");
		break;
	}
	return;
}

void transA_NestedStm(FILE *out, S_table venv, A_stm s) {
    transA_StmList(out, venv, s->u.ns);
	return;
}

void transA_IfStm(FILE *out, S_table venv, A_stm s) {
    expty et = transA_Exp(out, venv, s->u.if_stat.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, s->pos, "Exp in if stm should be integer!");
    transA_Stm(out, venv, s->u.if_stat.s1);
    transA_Stm(out, venv, s->u.if_stat.s2);
	return;
}

void transA_WhileStm(FILE *out, S_table venv, A_stm s) {
    expty et = transA_Exp(out, venv, s->u.while_stat.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, s->pos, "Exp in while stm should be integer!");
    transA_Stm(out, venv, s->u.while_stat.s);
	return;
}

void transA_AssignStm(FILE *out, S_table venv, A_stm s) {
    expty et1 = transA_Exp(out, venv, s->u.assign.arr);
    if (!et1 || !et1->location)
        trans_error(out, s->pos, "Must assign to a left value!");
    expty et2 = transA_Exp(out, venv, s->u.assign.value);
    if (!et1 || !et1->value || !et2 || !et2->value || et1->value->kind != et2->value->kind)
        trans_error(out, s->pos, "Assign type mismatch!");
	return;
}

void transA_ArrayInit(FILE *out, S_table venv, A_stm s) {
    expty et1 = transA_Exp(out, venv, s->u.array_init.arr);
    if (!et1 || !et1->location || !et1->value || et1->value->kind != Ty_array)
        trans_error(out, s->pos, "Must assign to a left array value!");
    expty et2 = transA_ExpList(out, venv, s->u.array_init.init_values);
    if (!et2 || !et2->value || et2->value->kind != Ty_array)
        trans_error(out, s->pos, "Assign array type mismatch!");
	return;
}

void transA_CallStm(FILE *out, S_table venv, A_stm s) {
    trans_error(out, s->pos, "TODO: type checking with class");
	return;
}

void transA_Continue(FILE *out, S_table venv, A_stm s) {
	return;
}

void transA_Break(FILE *out, S_table venv, A_stm s) {
	return;
}

void transA_Return(FILE *out, S_table venv, A_stm s) {
    expty et = transA_Exp(out, venv, s->u.e);
    // TODO: type checking with class
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, s->pos, "Main method should return integer!");
	return;
}

void transA_Putint(FILE *out, S_table venv, A_stm s) {
    expty et = transA_Exp(out, venv, s->u.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, s->pos, "Putint should be an integer!");
    return;
}

void transA_Putch(FILE *out, S_table venv, A_stm s) {
    expty et = transA_Exp(out, venv, s->u.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, s->pos, "Putch should be an integer!");
    return;
}

void transA_Putarray(FILE *out, S_table venv, A_stm s) {
    expty et1 = transA_Exp(out, venv, s->u.putarray.e1);
    if (!et1 || !et1->value || et1->value->kind != Ty_int)
        trans_error(out, s->pos, "Putarray should start with an integer!");
    expty et2 = transA_Exp(out, venv, s->u.putarray.e2);
    if (!et2 || !et2->value || et2->value->kind != Ty_array)
        trans_error(out, s->pos, "Putarray should end with an array!");
	return;
}

void transA_Starttime(FILE *out, S_table venv, A_stm s) {
    return;
}

void transA_Stoptime(FILE *out, S_table venv, A_stm s) {
    return;
}

expty transA_ExpList(FILE *out, S_table venv, A_expList el) {
    // TODO: type checking with class
    if (!el) return NULL;
	expty et = transA_Exp(out, venv, el->head);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, el->head->pos, "Unknown expression kind!");
    if (el->tail)
        return transA_ExpList(out, venv, el->tail);
    return ExpTy(NULL, Ty_Array(Ty_Int()), Ty_Array(Ty_Int()));
}

expty transA_Exp(FILE *out, S_table venv, A_exp e) {
    if (!e) return NULL;
	switch (e->kind) {
	case A_opExp:
		return transA_OpExp(out, venv, e);
	case A_arrayExp:
		return transA_ArrayExp(out, venv, e);
	case A_callExp:
		return transA_CallExp(out, venv, e);
	case A_classVarExp:
		return transA_ClassVarExp(out, venv, e);
	case A_boolConst:
		return transA_BoolConst(out, venv, e);
	case A_numConst:
		return transA_NumConst(out, venv, e);
	case A_lengthExp:
		return transA_LengthExp(out, venv, e);
	case A_idExp:
		return transA_IdExp(out, venv, e);
	case A_thisExp:
		return transA_ThisExp(out, venv, e);
	case A_newIntArrExp:
		return transA_NewIntArrExp(out, venv, e);
	case A_newObjExp:
		return transA_NewObjExp(out, venv, e);
	case A_notExp:
		return transA_NotExp(out, venv, e);
	case A_minusExp:
		return transA_MinusExp(out, venv, e);
	case A_escExp:
		return transA_EscExp(out, venv, e);
	case A_getint:
		return transA_Getint(out, venv, e);
	case A_getch:
		return transA_Getch(out, venv, e);
	case A_getarray:
		return transA_Getarray(out, venv, e);
	default:
        trans_error(out, e->pos, "Unknown expression kind!");
		break;
	}
	return NULL;
}

expty transA_OpExp(FILE *out, S_table venv, A_exp e) {
    expty et1 = transA_Exp(out, venv, e->u.op.left);
    if (!et1 || !et1->value || et1->value->kind != Ty_int)
        trans_error(out, e->pos, "OpExp should start with an integer!");
    expty et2 = transA_Exp(out, venv, e->u.op.right);
    if (!et2 || !et2->value || et2->value->kind != Ty_int)
        trans_error(out, e->pos, "OpExp should end with an integer!");
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_ArrayExp(FILE *out, S_table venv, A_exp e) {
	expty et1 = transA_Exp(out, venv, e->u.array_pos.arr);
    if (!et1 || !et1->value || et1->value->kind != Ty_array)
        trans_error(out, e->pos, "ArrayExp should start with a left array value!");
	expty et2 = transA_Exp(out, venv, e->u.array_pos.arr_pos);
    if (!et2 || !et2->value || et2->value->kind != Ty_int)
        trans_error(out, e->pos, "ArrayExp should end with an integer!");
    return ExpTy(NULL, Ty_Int(), Ty_Int());
}

expty transA_CallExp(FILE *out, S_table venv, A_exp e) {
    trans_error(out, e->pos, "TODO: type checking with class");
	return NULL;
}

expty transA_ClassVarExp(FILE *out, S_table venv, A_exp e) {
    trans_error(out, e->pos, "TODO: type checking with class");
	return NULL;
}

expty transA_BoolConst(FILE *out, S_table venv, A_exp e) {
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_NumConst(FILE *out, S_table venv, A_exp e) {
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_LengthExp(FILE *out, S_table venv, A_exp e) {
    expty et = transA_Exp(out, venv, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_array)
        trans_error(out, e->pos, "LengthExp should have an array value!");
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_IdExp(FILE *out, S_table venv, A_exp e) {
    E_enventry entry = S_look(venv, S_Symbol(e->u.v));
    if (!entry || entry->kind != E_varEntry)
        trans_error(out, e->pos, "Undefined variable!");
    return ExpTy(NULL, entry->u.var.value, entry->u.var.location);
}

expty transA_ThisExp(FILE *out, S_table venv, A_exp e) {
    trans_error(out, e->pos, "TODO: type checking with class");
	return NULL;
}

expty transA_NewIntArrExp(FILE *out, S_table venv, A_exp e) {
    expty et = transA_Exp(out, venv, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, e->pos, "NewIntArrExp should have an integer value!");
    return ExpTy(NULL, Ty_Array(Ty_Int()), NULL);
}

expty transA_NewObjExp(FILE *out, S_table venv, A_exp e) {
    trans_error(out, e->pos, "TODO: type checking with class");
	return NULL;
}

expty transA_NotExp(FILE *out, S_table venv, A_exp e) {
    expty et = transA_Exp(out, venv, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, e->pos, "NotExp should have an integer value!");
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_MinusExp(FILE *out, S_table venv, A_exp e) {
    expty et = transA_Exp(out, venv, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_int)
        trans_error(out, e->pos, "MinusExp should have an integer value!");
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_EscExp(FILE *out, S_table venv, A_exp e) {
    transA_StmList(out, venv, e->u.escExp.ns);
    return transA_Exp(out, venv, e->u.escExp.exp);
}

expty transA_Getint(FILE *out, S_table venv, A_exp e) {
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_Getch(FILE *out, S_table venv, A_exp e) {
    return ExpTy(NULL, Ty_Int(), NULL);
}

expty transA_Getarray(FILE *out, S_table venv, A_exp e) {
    expty et = transA_Exp(out, venv, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_array)
        trans_error(out, e->pos, "Getarray should have an array value!");
    return ExpTy(NULL, Ty_Int(), NULL);
}
