#include "semant.h"
#include <stdlib.h>
#include "symbol.h"
#include "table.h"
#include "temp.h"

/* debug */

#define SEM_DEBUG
#undef SEM_DEBUG // comment it if debug

/* global envs */

int SEM_ARCH_SIZE;

static S_table cenv;
static S_table venv;

E_enventry getClassEntry(S_symbol class_id) {
    E_enventry class_entry = S_look(cenv, class_id);
    if (!class_entry) return NULL;
    return class_entry;
}

E_enventry getClassVarEntry(S_symbol class_id, S_symbol var_id) {
    E_enventry class_entry = getClassEntry(class_id);
    S_table vtbl = class_entry->u.cls.vtbl;
    E_enventry var_entry = S_look(vtbl, var_id);
    if (!var_entry) return NULL;
    return var_entry;
}

E_enventry getClassMethEntry(S_symbol class_id, S_symbol meth_id) {
    E_enventry class_entry = getClassEntry(class_id);
    S_table mtbl = class_entry->u.cls.mtbl;
    E_enventry meth_entry = S_look(mtbl, meth_id);
    if (!meth_entry) return NULL;
    return meth_entry;
}

E_enventry getVtblVarEntry(S_table vtbl, S_symbol var_id) {
    E_enventry var_entry = S_look(vtbl, var_id);
    if (!var_entry) return NULL;
    return var_entry;
}

E_enventry getMtblMethEntry(S_table mtbl, S_symbol meth_id) {
    E_enventry meth_entry = S_look(mtbl, meth_id);
    if (!meth_entry) return NULL;
    return meth_entry;
}

E_enventry getVenvVarEntry(S_symbol var_id) {
    E_enventry var_entry = S_look(venv, var_id);
    if (!var_entry) return NULL;
    return var_entry;
}

E_enventry setCenv(S_symbol class_id, A_classDecl cd, S_symbol fa, E_status status, S_table vtbl, S_table mtbl) {
    E_enventry class_entry = E_ClassEntry(cd, fa, status, vtbl, mtbl);
    S_enter(cenv, class_id, class_entry);
    return class_entry;
}

E_enventry setVtbl(S_table vtbl, S_symbol var_id, A_varDecl vd, Ty_ty ty) {
    E_enventry var_entry = E_VarEntry(vd, ty, NULL);
    S_enter(vtbl, var_id, var_entry);
    return var_entry;
}

E_enventry setMtbl(S_table mtbl, S_symbol meth_id, A_methodDecl md, S_symbol from, Ty_ty ret, Ty_fieldList fl) {
    E_enventry meth_entry = E_MethodEntry(md, from, ret, fl);
    S_enter(mtbl, meth_id, meth_entry);
    return meth_entry;
}

E_enventry setVenv(S_symbol var_id, Ty_ty ty) {
    E_enventry var_entry = E_VarEntry(NULL, ty, Temp_newtemp());
    S_enter(venv, var_id, var_entry);
    return var_entry;
}

/* global symbols */

static S_symbol MAIN_CLASS;
static S_symbol cur_class_id = NULL;
static S_symbol cur_meth_id = NULL;

S_symbol getCurClassId() {
    return cur_class_id;
}

S_symbol getCurMethId() {
    return cur_meth_id;
}

void setCurClassId(S_symbol class_id) {
    cur_class_id = class_id;
}

void setCurMethId(S_symbol meth_id) {
    cur_meth_id = meth_id;
}

/* global while label stacks */

typedef struct while_stack_ *while_stack;
struct while_stack_ {
    Temp_label head;
    while_stack tail;
};

static while_stack whiletests = NULL;
static while_stack whileends = NULL;

void while_push(while_stack *head, Temp_label label) {
    while_stack stk = checked_malloc(sizeof(*stk));
    stk->head = label;
    stk->tail = *head;
    *head = stk;
}

void while_pop(while_stack *head) {
    assert(*head);
    *head = (*head)->tail;
}

Temp_label while_top(while_stack head) {
    return head->head;
}

void while_begin() {
    while_push(&whiletests, Temp_newlabel());
    while_push(&whileends, Temp_newlabel());
}

void while_end() {
    while_pop(&whiletests);
    while_pop(&whileends);
}

Temp_label getWhiletestsTop() {
    return while_top(whiletests);
}

Temp_label getWhileendsTop() {
    return while_top(whileends);
}

/* global class var and meth offset */

static S_table varoff;
static S_table methoff;
static int globaloff = 0;

void setClassVarOffset(S_symbol var_id) {
	void *var_entry = S_look(varoff, var_id);
	if (var_entry) return;
	int *off = checked_malloc(sizeof(*off));
	*off = globaloff++;
	S_enter(varoff, var_id, off);
}

void setClassMethOffset(S_symbol meth_id) {
	void *meth_entry = S_look(methoff, meth_id);
	if (meth_entry) return;
	int *off = checked_malloc(sizeof(*off));
	*off = globaloff++;
	S_enter(methoff, meth_id, off);
}

int getClassVarOffset(S_symbol var_id) {
	int *offset = S_look(varoff, var_id);
	return *offset;
}

int getClassMethOffset(S_symbol meth_id) {
	int *offset = S_look(methoff, meth_id);
	return *offset;
}

/* this temp */

static Temp_temp THIS_TEMP;

/* init globals */

void transInit(int arch_size) {
    SEM_ARCH_SIZE = arch_size;
    venv = S_empty();
    cenv = S_empty();
    MAIN_CLASS = S_Symbol("#main");
    setCenv(MAIN_CLASS, NULL, NULL, E_transFill, NULL, NULL); // dummy father
	varoff = S_empty();
	methoff = S_empty();
	THIS_TEMP = this();
    return;
}

/* util functions */

void transError(FILE *out, A_pos pos, string msg) {
    fprintf(out, "(line:%d pos:%d) %s\n", pos->line, pos->pos, msg);
    exit(1);
}

bool isExtendRelation(S_symbol fa_class_id, S_symbol son_class_id) {
    while (son_class_id) {
        if (fa_class_id == son_class_id) return TRUE;
        E_enventry son_class_entry = getClassEntry(son_class_id);
        if (!son_class_entry) break;
        S_symbol son_fa_class_id = son_class_entry->u.cls.fa;
        if (son_fa_class_id == MAIN_CLASS) break;
        son_class_id = son_fa_class_id;
    }
    return FALSE;
}

/* constructor */

expty ExpTy(Tr_exp exp, Ty_ty value, Ty_ty location) {
    expty et = checked_malloc(sizeof(*et));
    et->exp = exp;
    et->value = value;
    et->location = location;
    return et;
}

/* API */

T_funcDeclList transA_Prog(FILE *out, A_prog p, int arch_size) {
    transInit(arch_size); // init global vars
    transPreprocess(out, p->cdl); // check and build cenv
    return transSemant(out, p->cdl, p->m); // check class and main
}

/* type conversion */

Ty_ty transA_type(A_type t, string class_id_str) {
    switch (t->t) {
    case A_idType:
        if (!class_id_str) return NULL;
        return Ty_Name(S_Symbol(class_id_str), NULL);
    case A_intType:
        return Ty_Int();
    case A_intArrType:
        return Ty_Array(Ty_Int());
    default:
        return NULL;
    }
    return NULL;
}

/* preprocess */

void transPreprocess(FILE* out, A_classDeclList cdl) {
#ifdef SEM_DEBUG
    fprintf(out, "ClassDeclList_basic\n");
    fflush(out);
#endif
    transA_ClassDeclList_basic(out, cdl); // load basic class info into cenv
#ifdef SEM_DEBUG
	fprintf(out, "ClassDeclList_extend\n");
    fflush(out);
#endif
    transA_ClassDeclList_extend(out, cdl); // load class info with extend into cenv
    return;
}

void transA_ClassDeclList_basic(FILE *out, A_classDeclList cdl) {
    if (!cdl) return; // no classes
    transA_ClassDecl_basic(out, cdl->head);
    transA_ClassDeclList_basic(out, cdl->tail);
    return;
}

void transA_ClassDecl_basic(FILE *out, A_classDecl cd) {
    if (!cd) return;
    S_symbol class_id = S_Symbol(cd->id);
    // check redeclare
    E_enventry class_entry = getClassEntry(class_id);
    if (class_entry) {
        transError(out, cd->pos, "Redeclared class!");
        return;
    }
    // create class_entry
    S_symbol parentID = cd->parentID ? S_Symbol(cd->parentID) : MAIN_CLASS;
    class_entry = setCenv(class_id, cd, parentID, E_transInit, S_empty(), S_empty());
    // fill basic info into vtbl and mtbl
    transA_ClassVarDeclList_basic(out, class_entry->u.cls.vtbl, cd->vdl);
    transA_MethodDeclList_basic(out, class_entry->u.cls.mtbl, class_id, cd->mdl);
    return;
}

void transA_ClassVarDeclList_basic(FILE *out, S_table vtbl, A_varDeclList vdl) {
    if (!vdl) return; // no class vars
    transA_ClassVarDecl_basic(out, vtbl, vdl->head);
    transA_ClassVarDeclList_basic(out, vtbl, vdl->tail);
    return;
}

void transA_ClassVarDecl_basic(FILE *out, S_table vtbl, A_varDecl vd) {
    if (!vd) return;
    S_symbol var_id = S_Symbol(vd->v);
    // check redeclare
    E_enventry var_entry = getVtblVarEntry(vtbl, var_id);
    if (var_entry) {
        transError(out, vd->pos, "Redeclared class variable!");
        return;
    }
    // create var_entry
    Ty_ty var_ty = transA_type(vd->t, vd->t->id);
    if (!var_ty) {
        transError(out, vd->pos, "Unknown type kind!");
        return;
    }
    setVtbl(vtbl, var_id, vd, var_ty);
	setClassVarOffset(var_id);
    return;
}

void transA_MethodDeclList_basic(FILE *out, S_table mtbl, S_symbol classid, A_methodDeclList mdl) {
    if (!mdl) return; // no meths
    transA_MethodDecl_basic(out, mtbl, classid, mdl->head);
    transA_MethodDeclList_basic(out, mtbl, classid, mdl->tail);
    return;
}

void transA_MethodDecl_basic(FILE *out, S_table mtbl, S_symbol classid, A_methodDecl md) {
    if (!md) return;
    S_symbol meth_id = S_Symbol(md->id);
    // check redeclare
    E_enventry meth_entry = getMtblMethEntry(mtbl, meth_id);
    if (meth_entry) {
        transError(out, md->pos, "Redeclared class method!");
        return;
    }
    // create meth_entry
    Ty_ty ret_ty = transA_type(md->t, md->t->id);
    if (!ret_ty) {
        transError(out, md->pos, "Unknown type kind!");
        return;
    }
    S_beginScope(venv);
    Ty_fieldList fl = transA_FormalList_basic(out, md->fl);
    S_endScope(venv);
	Temp_resettemp();
    setMtbl(mtbl, meth_id, md, classid, ret_ty, fl);
	setClassMethOffset(meth_id);
    return;
}

Ty_fieldList transA_FormalList_basic(FILE *out, A_formalList fl) {
    if (!fl) return NULL; // no fl
    return Ty_FieldList(transA_Formal_basic(out, fl->head), transA_FormalList_basic(out, fl->tail));
}

Ty_field transA_Formal_basic(FILE *out, A_formal f) {
    if (!f) return NULL;
    S_symbol var_id = S_Symbol(f->id);
    // check redeclare
    E_enventry var_entry = getVenvVarEntry(var_id);
    if (var_entry) {
        transError(out, f->pos, "Redeclared method formal variable!");
        return NULL;
    }
    // create var_entry
    Ty_ty var_ty = transA_type(f->t, f->t->id);
    if (!var_ty) {
        transError(out, f->pos, "Unknown type kind!");
        return NULL;
    }
    setVenv(var_id, var_ty);
    return Ty_Field(var_id, var_ty);
}

void transA_ClassDeclList_extend(FILE *out, A_classDeclList cdl) {
    if (!cdl) return; // no classes
    transA_ClassDecl_extend(out, cdl->head);
    transA_ClassDeclList_extend(out, cdl->tail);
    return;
}

void transA_ClassDecl_extend(FILE *out, A_classDecl cd) {
    if (!cd) return;
    S_symbol class_id = S_Symbol(cd->id);
    // get class_entry
    E_enventry class_entry = getClassEntry(class_id);
    if (!class_entry) {
        transError(out, cd->pos, "Undefined class!");
        return;
    }
    // check loop
    switch (class_entry->u.cls.status) {
    case E_transFill: // has extended
        return;
    case E_transFind: // loop
        transError(out, cd->pos, "Cyclic class extend!");
        return;
    case E_transInit: // to be extended
        break;
    default:
        transError(out, cd->pos, "Unknown trans status!");
        return;
    }
    class_entry->u.cls.status = E_transFind;
    // get fa_class_entry
    S_symbol fa_class_id = class_entry->u.cls.fa;
    if (fa_class_id == MAIN_CLASS) { // no fa
        class_entry->u.cls.status = E_transFill; // no need to extend
        return;
    }
    E_enventry fa_class_entry = getClassEntry(fa_class_id);
    if (!fa_class_entry) {
        transError(out, cd->pos, "Undefined class!");
        return;
    }
    // extend fa first
    transA_ClassDecl_extend(out, fa_class_entry->u.cls.cd);
    // copy vars from fa
    S_table fa_vtbl = fa_class_entry->u.cls.vtbl;
    S_table vtbl = class_entry->u.cls.vtbl;
    void *top = fa_vtbl->top;
    while (top) {
        binder b = S_getBinder(fa_vtbl, top);
        S_symbol fa_var_id = (S_symbol) b->key;
        E_enventry fa_var_entry = (E_enventry) b->value;
        // check redeclare
        E_enventry var_entry = getVtblVarEntry(vtbl, fa_var_id);
        if (var_entry) { // override not allowed
            transError(out, var_entry->u.var.vd->pos, "Redeclared class variable!");
            return;
        }
        // inherit fa_var_entry
        setVtbl(vtbl, fa_var_id, fa_var_entry->u.var.vd, fa_var_entry->u.var.ty);
        top = b->prevtop;
    }
    // copy meths from fa
    S_table fa_mtbl = fa_class_entry->u.cls.mtbl;
    S_table mtbl = class_entry->u.cls.mtbl;
    top = fa_mtbl->top;
    while (top) {
        binder b = S_getBinder(fa_mtbl, top);
        S_symbol fa_meth_id = (S_symbol) b->key;
        E_enventry fa_meth_entry = (E_enventry) b->value;
        // check redeclare
        E_enventry meth_entry = getMtblMethEntry(mtbl, fa_meth_id);
        if (meth_entry) { // signature must be identical
            // check ret
            Ty_ty ret_ty = meth_entry->u.meth.ret;
            Ty_ty fa_ret_ty = fa_meth_entry->u.meth.ret;
            if (ret_ty->kind != fa_ret_ty->kind) {
                transError(out, meth_entry->u.meth.md->pos, "Mismatch return type!");
                return;
            }
            if (ret_ty->kind == Ty_name) {
                if (ret_ty->u.name.sym != fa_ret_ty->u.name.sym) {
                    transError(out, meth_entry->u.meth.md->pos, "Mismatch return type!");
                    return;
                }
            }
            // check fl
            Ty_fieldList fa_fl = fa_meth_entry->u.meth.fl;
            A_formalList fl = meth_entry->u.meth.md->fl;
			S_beginScope(venv);
            transA_FormalList(out, fa_fl, fl, meth_entry->u.meth.md->pos);
			S_endScope(venv);
			Temp_resettemp();
            top = b->prevtop;
            continue;
        }
        // inherit fa_meth_entry
        setMtbl(mtbl, fa_meth_id, fa_meth_entry->u.meth.md, fa_meth_entry->u.meth.from, fa_meth_entry->u.meth.ret, fa_meth_entry->u.meth.fl);
        top = b->prevtop;
    }
    class_entry->u.cls.status = E_transFill; // finish extend
    return;
}

/* semantic analysis */

T_funcDeclList transSemant(FILE *out, A_classDeclList cdl, A_mainMethod m) {
#ifdef SEM_DEBUG
    fprintf(out, "ClassDeclList\n");
    fflush(out);
#endif
    T_funcDeclList class_methods = transA_ClassDeclList(out, cdl);
#ifdef SEM_DEBUG
    fprintf(out, "MainMethod\n");
    fflush(out);
#endif
    T_funcDecl main_method = transA_MainMethod(out, m);
    return Tr_FuncDeclList(main_method, class_methods);
}

T_funcDeclList transA_ClassDeclList(FILE *out, A_classDeclList cdl) {
    if (!cdl) return NULL; // no classes
    T_funcDeclList first = transA_ClassDecl(out, cdl->head);
    T_funcDeclList second = transA_ClassDeclList(out, cdl->tail);
    return Tr_ChainFuncDeclList(first, second);
}

T_funcDeclList transA_ClassDecl(FILE *out, A_classDecl cd) {
    if (!cd) return NULL;
#ifdef SEM_DEBUG
    fprintf(out, "ClassDecl %d:%d\n", cd->pos->line, cd->pos->pos);
    fflush(out);
#endif
    S_symbol class_id = S_Symbol(cd->id);
    // set cur_class_id
    setCurClassId(class_id);
    // get class_entry
    E_enventry class_entry = getClassEntry(class_id);
    if (!class_entry) {
        transError(out, cd->pos, "Undefined class!");
        NULL;
    }
    // check class var init exp
    transA_ClassVarDeclList(out, class_entry->u.cls.vtbl, cd->vdl);
    // check method contents
    return transA_MethodDeclList(out, class_entry->u.cls.mtbl, cd->mdl);
}

void transA_ClassVarDeclList(FILE *out, S_table vtbl, A_varDeclList vdl) {
    if (!vdl) return; // no vars
    transA_ClassVarDecl(out, vtbl, vdl->head);
    transA_ClassVarDeclList(out, vtbl, vdl->tail);
    return;
}

void transA_ClassVarDecl(FILE *out, S_table vtbl, A_varDecl vd) {
    if (!vd) return;
#ifdef SEM_DEBUG
    fprintf(out, "ClassVarDecl %d:%d\n", vd->pos->line, vd->pos->pos);
    fflush(out);
#endif
    S_symbol var_id = S_Symbol(vd->v);
    // we have checked redeclare in preprocess!
    // get var_entry
    E_enventry var_entry = getVtblVarEntry(vtbl, var_id);
    if (!var_entry) {
        transError(out, vd->pos, "Undefined class var!");
        return;
    }
    // vd is var_entry->u.var.vd, as in preprocess!
    // check var_ty and its init exp
    Ty_ty var_ty = var_entry->u.var.ty;
    switch (var_ty->kind) {
    case Ty_name: { // check if class type exists
        E_enventry class_entry = getClassEntry(var_ty->u.name.sym);
        if (!class_entry) {
            transError(out, var_entry->u.var.vd->pos, "Undefined class!");
            return;
        }
        if (vd->elist) {
            transError(out, vd->pos, "Cannot init class!");
            return;
        }
        return;
    }
    case Ty_int: {
        if (vd->elist) {
            transA_Exp_IntConst_silent(out, vd->elist->head);
            if (vd->elist->tail) {
                transError(out, vd->pos, "Cannot init int with array!");
                return;
            }
        }
        return;
    }
    case Ty_array: {
        if (vd->elist) {
            transA_ExpList_IntConst_silent(out, vd->elist);
        }
        return;
    }
    default:
        assert(0);
    }
}

T_funcDeclList transA_MethodDeclList(FILE *out, S_table mtbl, A_methodDeclList mdl) {
    if (!mdl) return NULL; // no meths
    T_funcDecl fd = transA_MethodDecl(out, mtbl, mdl->head);
    T_funcDeclList fdl = transA_MethodDeclList(out, mtbl, mdl->tail);
    return Tr_FuncDeclList(fd, fdl);
}

T_funcDecl transA_MethodDecl(FILE *out, S_table mtbl, A_methodDecl md) {
    if (!md) return NULL;
#ifdef SEM_DEBUG
    fprintf(out, "ClassMethodDecl %d:%d\n", md->pos->line, md->pos->pos);
    fflush(out);
#endif
    S_symbol meth_id = S_Symbol(md->id);
    // set cur_meth_id
    setCurMethId(meth_id);
    // we have checked redeclare in preprocess!
    // get meth_entry
    E_enventry meth_entry = getMtblMethEntry(mtbl, meth_id);
    if (!meth_entry) {
        transError(out, md->pos, "Undefined class meth!");
        return NULL;
    }
    // md is meth_entry->u.meth.md, as in preprocess!
    // check ret_ty
    Ty_ty ret_ty = meth_entry->u.meth.ret;
    if (ret_ty->kind == Ty_name) {
        E_enventry class_entry = getClassEntry(ret_ty->u.name.sym);
        if (!class_entry) {
            transError(out, md->pos, "Undefined class!");
            return NULL;
        }
    }
    // check method
    S_beginScope(venv);
    Ty_fieldList fl = meth_entry->u.meth.fl;
    // md->fl corresponds to fl, as in preprocess!
    Temp_tempList paras = transA_FormalList(out, fl, md->fl, md->pos);
	paras = Temp_TempList(THIS_TEMP, paras);
    Tr_exp vdl = transA_VarDeclList(out, md->vdl);
    Tr_exp sl = transA_StmList(out, md->sl);
    S_endScope(venv);
	// Temp_resettemp();
    return Tr_ClassMethod((S_name(S_link(getCurClassId(), getCurMethId()))), paras, vdl, sl);
}

Temp_tempList transA_FormalList(FILE *out, Ty_fieldList fieldList, A_formalList fl, A_pos pos) {
    if (!fieldList && !fl) return NULL; // tail
    if (fieldList && !fl) {
        transError(out, pos, "Missing class method argument!");
        return NULL;
    }
    if (!fieldList && fl) {
        transError(out, pos, "Exceeding class method argument!");
        return NULL;
    }
    Temp_temp e = transA_Formal(out, fieldList->head, fl->head);
    Temp_tempList el = transA_FormalList(out, fieldList->tail, fl->tail, pos);
    return Temp_TempList(e, el);
}

Temp_temp transA_Formal(FILE *out, Ty_field field, A_formal f) {
    if (!(field && f)) {
        transError(out, A_Pos(0, 0), "Bad usage of Ty_Field or A_Formal!");
        return NULL;
    }
    if (field->ty->kind == Ty_name) {
        E_enventry class_entry = getClassEntry(field->ty->u.name.sym);
        if (!class_entry) {
            transError(out, f->pos, "Undefined class!");
            return NULL;
        }
    }
    setVenv(field->name, field->ty);
    E_enventry var_entry = getVenvVarEntry(field->name);
	return var_entry->u.var.tmp;
}

Tr_exp transA_VarDeclList(FILE *out, A_varDeclList vdl) {
    if (!vdl) return NULL; // no vars
    Tr_exp head = transA_VarDecl(out, vdl->head);
    Tr_exp tail = transA_VarDeclList(out, vdl->tail);
    return Tr_StmList(head, tail);
}

Tr_exp transA_VarDecl(FILE *out, A_varDecl vd) {
    if (!vd) return NULL;
#ifdef SEM_DEBUG
    fprintf(out, "VarDecl %d:%d\n", vd->pos->line, vd->pos->pos);
    fflush(out);
#endif
    S_symbol var_id = S_Symbol(vd->v);
    // check redeclare
    E_enventry var_entry = getVenvVarEntry(var_id);
    if (var_entry) {
        transError(out, vd->pos, "Redeclared variable!");
        return NULL;
    }
    // create var_entry
    Ty_ty var_ty;
    switch (vd->t->t) {
    case A_idType: {
        S_symbol class_id = S_Symbol(vd->t->id);
        E_enventry class_entry = getClassEntry(class_id);
        if (!class_entry) {
            transError(out, vd->pos, "Undefined class!");
            return NULL;
        }
        var_ty = Ty_Name(class_id, NULL);
        setVenv(var_id, var_ty);
        return NULL;
    }
    case A_intType: {
        Tr_exp init = NULL;
        if (vd->elist) {
            init = transA_Exp_IntConst(out, vd->elist->head);
            if (vd->elist->tail) {
                transError(out, vd->pos, "Cannot init int with array!");
                return NULL;
            }
        }
        var_ty = Ty_Int();
        setVenv(var_id, var_ty);
        if (!init) return NULL;
        var_entry = getVenvVarEntry(var_id);
        return Tr_AssignStm(Tr_IdExp(var_entry->u.var.tmp), init);
    }
    case A_intArrType: {
        Tr_expList init = NULL;
        if (vd->elist) {
            init = transA_ExpList_IntConst(out, vd->elist);
        }
        var_ty = Ty_Array(Ty_Int());
        setVenv(var_id, var_ty);
        if (!init) return NULL;
        var_entry = getVenvVarEntry(var_id);
        return Tr_ArrayInit(Tr_IdExp(var_entry->u.var.tmp), init);
    }
    default:
        assert(0);
    }
}

T_funcDecl transA_MainMethod(FILE *out, A_mainMethod main) {
    if (!main) {
        transError(out, A_Pos(1, 1), "Missing main method!");
        return NULL;
    }
    setCurClassId(MAIN_CLASS);
    setCurMethId(MAIN_CLASS);
    S_beginScope(venv);
    Tr_exp vdl = transA_VarDeclList(out, main->vdl);
    Tr_exp sl = transA_StmList(out, main->sl);
    S_endScope(venv);
	// Temp_resettemp();
    return Tr_MainMethod(vdl, sl);
}

Tr_exp transA_StmList(FILE *out, A_stmList sl) {
    if (!sl) return NULL; // no stms
    Tr_exp head = transA_Stm(out, sl->head);
    Tr_exp tail = transA_StmList(out, sl->tail);
    return Tr_StmList(head, tail);
}

Tr_exp transA_Stm(FILE *out, A_stm s) {
    if (!s) return NULL;
#ifdef SEM_DEBUG
    fprintf(out, "Stm %d:%d\n", s->pos->line, s->pos->pos);
    fflush(out);
#endif
    switch (s->kind) {
    case A_nestedStm:
        return transA_NestedStm(out, s);
    case A_ifStm:
        return transA_IfStm(out, s);
    case A_whileStm:
        return transA_WhileStm(out, s);
    case A_assignStm:
        return transA_AssignStm(out, s);
    case A_arrayInit:
        return transA_ArrayInit(out, s);
    case A_callStm:
        return transA_CallStm(out, s);
    case A_continue:
        return transA_Continue(out, s);
    case A_break:
        return transA_Break(out, s);
    case A_return:
        return transA_Return(out, s);
    case A_putint:
        return transA_Putint(out, s);
    case A_putarray:
        return transA_Putarray(out, s);
    case A_putch:
        return transA_Putch(out, s);
    case A_starttime:
        return transA_Starttime(out, s);
    case A_stoptime:
        return transA_Stoptime(out, s);
    default:
        assert(0);
    }
}

Tr_exp transA_NestedStm(FILE *out, A_stm s) {
    return transA_StmList(out, s->u.ns);
}

Tr_exp transA_IfStm(FILE *out, A_stm s) {
    expty et = transA_Exp(out, s->u.if_stat.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, s->pos, "Exp in if stm should be integer!");
        return NULL;
    }
    Tr_exp then = transA_Stm(out, s->u.if_stat.s1);
    Tr_exp elsee = transA_Stm(out, s->u.if_stat.s2);
    return Tr_IfStm(et->exp, then, elsee);
}

Tr_exp transA_WhileStm(FILE *out, A_stm s) {
    while_begin();
    expty et = transA_Exp(out, s->u.while_stat.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, s->pos, "Exp in while stm should be integer!");
        return NULL;
    }
    Tr_exp loop = transA_Stm(out, s->u.while_stat.s);
    Tr_exp ret = Tr_WhileStm(et->exp, loop, getWhiletestsTop(), getWhileendsTop());
    while_end();
    return ret;
}

Tr_exp transA_AssignStm(FILE *out, A_stm s) {
    expty et1 = transA_Exp(out, s->u.assign.arr);
    if (!et1 || !et1->location) {
        transError(out, s->pos, "Must assign to a left value!");
        return NULL;
    }
    assert(et1->location == et1->value);
    expty et2 = transA_Exp(out, s->u.assign.value);
    if (!et2 || !et2->value) {
        transError(out, s->pos, "Must assign a value!");
        return NULL;
    }
    if (et1->value->kind != et2->value->kind) {
        transError(out, s->pos, "Uncompatible type!");
        return NULL;
    }
    if (et1->value->kind == Ty_name && et2->value->kind == Ty_name) {
        if (!isExtendRelation(et1->value->u.name.sym, et2->value->u.name.sym)) {
            transError(out, s->pos, "Uncompatible type!");
            return NULL;
        }
    }
    return Tr_AssignStm(et1->exp, et2->exp);
}

Tr_exp transA_ArrayInit(FILE *out, A_stm s) {
    expty et = transA_Exp(out, s->u.array_init.arr);
    if (!et || !et->location || et->location->kind != Ty_array) {
        transError(out, s->pos, "Must assign to a left array value!");
        return NULL;
    }
    assert(et->location == et->value);
    Tr_expList init = transA_ExpList_Int(out, s->u.array_init.init_values);
    return Tr_ArrayInit(et->exp, init);
}

Tr_exp transA_CallStm(FILE *out, A_stm s) {
    expty et = transA_Exp(out, s->u.call_stat.obj);
    if (!et || !et->value || et->value->kind != Ty_name) {
        transError(out, s->pos, "Must call a class value!");
        return NULL;
    }
    E_enventry meth_entry = getClassMethEntry(et->value->u.name.sym, S_Symbol(s->u.call_stat.fun));
    if (!meth_entry) {
        transError(out, s->pos, "Undefined class method!");
        return NULL;
    }
    Ty_fieldList fl = meth_entry->u.meth.fl;
	Tr_expList el = transA_ExpList_Call(out, fl, s->u.call_stat.el, s->pos);
	string meth = S_name(S_Symbol(meth_entry->u.meth.md->id));
	Tr_exp pos = Tr_ClassMethExp(et->exp, Tr_NumConst(getClassMethOffset(S_Symbol(meth_entry->u.meth.md->id))));
	return Tr_CallStm(meth, pos, et->exp, el);
}

Tr_exp transA_Continue(FILE *out, A_stm s) {
    if (getWhiletestsTop() == NULL) {
        transError(out, s->pos, "Continue must be inside while!");
        return NULL;
    }
    return Tr_Continue(getWhiletestsTop());
}

Tr_exp transA_Break(FILE *out, A_stm s) {
    if (getWhileendsTop() == NULL) {
        transError(out, s->pos, "Break must be inside while!");
        return NULL;
    }
    return Tr_Break(getWhileendsTop());
}

Tr_exp transA_Return(FILE *out, A_stm s) {
    expty et = transA_Exp(out, s->u.e);
    if (!et || !et->value) {
        transError(out, s->pos, "Must return a value!");
        return NULL;
    }
    if (getCurClassId() == MAIN_CLASS) {
        if (et->value->kind != Ty_int) {
            transError(out, s->pos, "Main method should return integer!");
            return NULL;
        }
        return Tr_Return(et->exp);
    }
    E_enventry meth_entry = getClassMethEntry(getCurClassId(), getCurMethId());
    if (!meth_entry) {
        transError(out, s->pos, "Undefined class method!");
        return NULL;
    }
    Ty_ty ret_ty = meth_entry->u.meth.ret;
    if (et->value->kind != ret_ty->kind) {
        transError(out, s->pos, "Uncompatible type!");
        return NULL;
    }
    if (et->value->kind == Ty_name && ret_ty->kind == Ty_name) {
        if (!isExtendRelation(ret_ty->u.name.sym, et->value->u.name.sym)) {
            transError(out, s->pos, "Uncompatible type!");
            return NULL;
        }
    }
    return Tr_Return(et->exp);
}

Tr_exp transA_Putint(FILE *out, A_stm s) {
    expty et = transA_Exp(out, s->u.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, s->pos, "Putint should be an integer!");
        return NULL;
    }
    return Tr_Putint(et->exp);
}

Tr_exp transA_Putch(FILE *out, A_stm s) {
    expty et = transA_Exp(out, s->u.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, s->pos, "Putch should be an integer!");
        return NULL;
    }
    return Tr_Putch(et->exp);
}

Tr_exp transA_Putarray(FILE *out, A_stm s) {
    expty et1 = transA_Exp(out, s->u.putarray.e1);
    if (!et1 || !et1->value || et1->value->kind != Ty_int) {
        transError(out, s->pos, "Putarray should start with an integer!");
        return NULL;
    }
    expty et2 = transA_Exp(out, s->u.putarray.e2);
    if (!et2 || !et2->value || et2->value->kind != Ty_array) {
        transError(out, s->pos, "Putarray should end with an array!");
        return NULL;
    }
    return Tr_Putarray(et1->exp, et2->exp);
}

Tr_exp transA_Starttime(FILE *out, A_stm s) {
    return Tr_Starttime();
}

Tr_exp transA_Stoptime(FILE *out, A_stm s) {
    return Tr_Stoptime();
}


void transA_ExpList_IntConst_silent(FILE *out, A_expList el) {
	if (!el) return; // no ints
	transA_Exp_IntConst(out, el->head);
	transA_ExpList_IntConst(out, el->tail);
	return;
}

void transA_Exp_IntConst_silent(FILE *out, A_exp e) {
	if (!e) return;
	if (e->kind != A_numConst) {
		transError(out, e->pos, "Not int const!");
		return;
	}
	return;
}

Tr_expList transA_ExpList_IntConst(FILE *out, A_expList el) {
    if (!el) return NULL; // no ints
    Tr_exp head = transA_Exp_IntConst(out, el->head);
    Tr_expList tail = transA_ExpList_IntConst(out, el->tail);
    return Tr_ExpList(head, tail);
}

Tr_exp transA_Exp_IntConst(FILE *out, A_exp e) {
    if (!e) return NULL;
    if (e->kind != A_numConst) {
        transError(out, e->pos, "Not int const!");
        return NULL;
    }
    return Tr_NumConst(e->u.num);
}

Tr_expList transA_ExpList_Int(FILE *out, A_expList el) {
    if (!el) return NULL; // no ints
    Tr_exp head = transA_Exp_Int(out, el->head);
    Tr_expList tail = transA_ExpList_Int(out, el->tail);
    return Tr_ExpList(head, tail);
}

Tr_exp transA_Exp_Int(FILE *out, A_exp e) {
    if (!e) return NULL;
    expty et = transA_Exp(out, e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, e->pos, "Not int!");
        return NULL;
    }
    return et->exp;
}

Tr_expList transA_ExpList_Call(FILE *out, Ty_fieldList fieldList, A_expList el, A_pos pos) {
    if (!fieldList && !el) return NULL;
    if (fieldList && !el) {
        transError(out, pos, "Missing call stm argument!");
        return NULL;
    }
    if (!fieldList && el) {
        transError(out, pos, "Exceeding call stm argument!");
        return NULL;
    }
    Tr_exp head = transA_Exp_Call(out, fieldList->head, el->head);
    Tr_expList tail = transA_ExpList_Call(out, fieldList->tail, el->tail, pos);
    return Tr_ExpList(head, tail);
}

Tr_exp transA_Exp_Call(FILE *out, Ty_field field, A_exp e) {
    if (!(field && e)) {
        transError(out, A_Pos(0, 0), "Bad usage of Ty_Field or A_Exp!");
        return NULL;
    }
    expty et = transA_Exp(out, e);
    if (!et || !et->value || et->value->kind != field->ty->kind) {
        transError(out, e->pos, "Uncompatible type!");
        return NULL;
    }
    if (et->value->kind == Ty_name && field->ty->kind == Ty_name) {
        if (!isExtendRelation(field->ty->u.name.sym, et->value->u.name.sym)) {
            transError(out, e->pos, "Uncompatible type!");
            return NULL;
        }
    }
    return et->exp;
}

expty transA_Exp(FILE *out, A_exp e) {
    if (!e) return NULL;
#ifdef SEM_DEBUG
    fprintf(out, "Exp %d:%d\n", e->pos->line, e->pos->pos);
    fflush(out);
#endif
    switch (e->kind) {
    case A_opExp:
        return transA_OpExp(out, e);
    case A_arrayExp:
        return transA_ArrayExp(out, e);
    case A_callExp:
        return transA_CallExp(out, e);
    case A_classVarExp:
        return transA_ClassVarExp(out, e);
    case A_boolConst:
        return transA_BoolConst(out, e);
    case A_numConst:
        return transA_NumConst(out, e);
    case A_lengthExp:
        return transA_LengthExp(out, e);
    case A_idExp:
        return transA_IdExp(out, e);
    case A_thisExp:
        return transA_ThisExp(out, e);
    case A_newIntArrExp:
        return transA_NewIntArrExp(out, e);
    case A_newObjExp:
        return transA_NewObjExp(out, e);
    case A_notExp:
        return transA_NotExp(out, e);
    case A_minusExp:
        return transA_MinusExp(out, e);
    case A_escExp:
        return transA_EscExp(out, e);
    case A_getint:
        return transA_Getint(out, e);
    case A_getch:
        return transA_Getch(out, e);
    case A_getarray:
        return transA_Getarray(out, e);
    default:
        assert(0);
    }
}

expty transA_OpExp(FILE *out, A_exp e) {
    expty et1 = transA_Exp(out, e->u.op.left);
    if (!et1 || !et1->value || et1->value->kind != Ty_int) {
        transError(out, e->pos, "OpExp should start with an integer!");
        return NULL;
    }
    expty et2 = transA_Exp(out, e->u.op.right);
    if (!et2 || !et2->value || et2->value->kind != Ty_int) {
        transError(out, e->pos, "OpExp should end with an integer!");
        return NULL;
    }
    return ExpTy(Tr_OpExp(e->u.op.oper, et1->exp, et2->exp), Ty_Int(), NULL);
}

expty transA_ArrayExp(FILE *out, A_exp e) {
    expty et1 = transA_Exp(out, e->u.array_pos.arr);
    if (!et1 || !et1->value || et1->value->kind != Ty_array) {
        transError(out, e->pos, "ArrayExp should start with a left array value!");
        return NULL;
    }
    expty et2 = transA_Exp(out, e->u.array_pos.arr_pos);
    if (!et2 || !et2->value || et2->value->kind != Ty_int) {
        transError(out, e->pos, "ArrayExp should end with an integer!");
        return NULL;
    }
    return ExpTy(Tr_ArrayExp(et1->exp, et2->exp), Ty_Int(), Ty_Int());
}

expty transA_CallExp(FILE *out, A_exp e) {
    expty et1 = transA_Exp(out, e->u.call.obj);
    if (!et1 || !et1->value || et1->value->kind != Ty_name) {
        transError(out, e->pos, "Must call a class value!");
        return NULL;
    }
    E_enventry meth_entry = getClassMethEntry(et1->value->u.name.sym, S_Symbol(e->u.call.fun));
    if (!meth_entry) {
        transError(out, e->pos, "Undefined class method!");
        return NULL;
    }
    Ty_fieldList fl = meth_entry->u.meth.fl;
    Tr_expList el = transA_ExpList_Call(out, fl, e->u.call.el, e->pos);
    Ty_ty ret_ty = meth_entry->u.meth.ret;
	string meth = S_name(S_Symbol(meth_entry->u.meth.md->id));
	Tr_exp pos = Tr_ClassMethExp(et1->exp, Tr_NumConst(getClassMethOffset(S_Symbol(meth_entry->u.meth.md->id))));
    return ExpTy(Tr_CallExp(meth, pos, et1->exp, el), ret_ty, ret_ty);
}

expty transA_ClassVarExp(FILE *out, A_exp e) {
    expty et1 = transA_Exp(out, e->u.call.obj);
    if (!et1 || !et1->value || et1->value->kind != Ty_name) {
        transError(out, e->pos, "Must call a left class value!");
        return NULL;
    }
    E_enventry var_entry = getClassVarEntry(et1->value->u.name.sym, S_Symbol(e->u.classvar.var));
    if (!var_entry) {
        transError(out, e->pos, "Undefined class variable!");
        return NULL;
    }
    Ty_ty var_ty = var_entry->u.var.ty;
    return ExpTy(Tr_ClassVarExp(et1->exp, Tr_NumConst(getClassVarOffset(S_Symbol(var_entry->u.var.vd->v)))), var_ty, var_ty);
}

expty transA_BoolConst(FILE *out, A_exp e) {
    return ExpTy(Tr_BoolConst(e->u.b), Ty_Int(), NULL);
}

expty transA_NumConst(FILE *out, A_exp e) {
    return ExpTy(Tr_NumConst(e->u.num), Ty_Int(), NULL);
}

expty transA_LengthExp(FILE *out, A_exp e) {
    expty et = transA_Exp(out, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_array) {
        transError(out, e->pos, "LengthExp should have an array value!");
        return NULL;
    }
    return ExpTy(Tr_LengthExp(et->exp), Ty_Int(), NULL);
}

expty transA_IdExp(FILE *out, A_exp e) {
    E_enventry var_entry = getVenvVarEntry(S_Symbol(e->u.v));
    if (!var_entry) {
        transError(out, e->pos, "Undefined variable!");
        return NULL;
    }
    Ty_ty id_ty = var_entry->u.var.ty;
    return ExpTy(Tr_IdExp(var_entry->u.var.tmp), id_ty, id_ty);
}

expty transA_ThisExp(FILE *out, A_exp e) {
    if (getCurClassId() == MAIN_CLASS) {
        transError(out, e->pos, "Main method cannot call this!");
        return NULL;
    }
    E_enventry class_entry = getClassEntry(getCurClassId());
    if (!class_entry) {
        transError(out, e->pos, "Undefined class!");
        return NULL;
    }
    return ExpTy(Tr_ThisExp(THIS_TEMP), Ty_Name(getCurClassId(), NULL), NULL);
}

expty transA_NewIntArrExp(FILE *out, A_exp e) {
    expty et = transA_Exp(out, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, e->pos, "NewIntArrExp should have an integer value!");
        return NULL;
    }
    return ExpTy(Tr_NewIntArrExp(et->exp), Ty_Array(Ty_Int()), NULL);
}

expty transA_NewObjExp(FILE *out, A_exp e) {
    S_symbol class_id = S_Symbol(e->u.v);
    E_enventry class_entry = getClassEntry(class_id);
    if (!class_entry) {
        transError(out, e->pos, "Undefined class!");
        return NULL;
    }

    // translate
    Tr_exp temp = Tr_IdExp(Temp_newtemp());
    Tr_exp init_stm = Tr_AssignStm(temp, Tr_NewObjExp(Tr_NumConst(globaloff)));
    // init vars
#ifdef SEM_DEBUG
    fprintf(out, "init vars...\n");
    fflush(out);
#endif
    S_table vtbl = class_entry->u.cls.vtbl;
    void *top = vtbl->top;
    while (top) {
        binder b = S_getBinder(vtbl, top);
        S_symbol var_id = (S_symbol) b->key;
#ifdef SEM_DEBUG
        fprintf(out, "%s...\n", S_name(var_id));
        fflush(out);
#endif
        E_enventry var_entry = S_look(vtbl, var_id);
        A_varDecl vd = var_entry->u.var.vd;
        Ty_ty ty = var_entry->u.var.ty;
        if (ty->kind == Ty_name || !(vd->elist)) { // no need to init
            top = b->prevtop;
            continue;
        }
        Tr_exp pos = Tr_ClassVarExp(temp, Tr_NumConst(getClassVarOffset(var_id)));
        if (ty->kind == Ty_int) {
            Tr_exp init = transA_Exp_IntConst(out, vd->elist->head);
            init_stm = Tr_StmList(init_stm, Tr_AssignStm(pos, init));
        } else {
            Tr_expList init = transA_ExpList_IntConst(out, vd->elist);
            init_stm = Tr_StmList(init_stm, Tr_ArrayInit(pos, init));
        }
        top = b->prevtop;
    }
    // init meths
#ifdef SEM_DEBUG
    fprintf(out, "init meths...\n");
    fflush(out);
#endif
    S_table mtbl = class_entry->u.cls.mtbl;
    top = mtbl->top;
    while (top) {
        binder b = S_getBinder(mtbl, top);
        S_symbol meth_id = (S_symbol) b->key;
        E_enventry meth_entry = S_look(mtbl, meth_id);
        Tr_exp pos = Tr_ClassMethExp(temp, Tr_NumConst(getClassMethOffset(meth_id)));
        Tr_exp label = Tr_ClassMethLabel(Temp_namedlabel(S_name(S_link(meth_entry->u.meth.from, meth_id))));
#ifdef SEM_DEBUG
        fprintf(out, "%s...\n", S_name(S_link(meth_entry->u.meth.from, meth_id)));
        fflush(out);
#endif
        init_stm = Tr_StmList(init_stm, Tr_AssignStm(pos, label));
        top = b->prevtop;
    }

    return ExpTy(Tr_EscExp(init_stm, temp), Ty_Name(class_id, NULL), NULL);
}

expty transA_NotExp(FILE *out, A_exp e) {
    expty et = transA_Exp(out, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, e->pos, "NotExp should have an integer value!");
        return NULL;
    }
    return ExpTy(Tr_NotExp(et->exp), Ty_Int(), NULL);
}

expty transA_MinusExp(FILE *out, A_exp e) {
    expty et = transA_Exp(out, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_int) {
        transError(out, e->pos, "MinusExp should have an integer value!");
        return NULL;
    }
    return ExpTy(Tr_MinusExp(et->exp), Ty_Int(), NULL);
}

expty transA_EscExp(FILE *out, A_exp e) {
    Tr_exp stm = transA_StmList(out, e->u.escExp.ns);
    expty et = transA_Exp(out, e->u.escExp.exp);
    return ExpTy(Tr_EscExp(stm, et->exp), et->value, et->location);
}

expty transA_Getint(FILE *out, A_exp e) {
    return ExpTy(Tr_Getint(), Ty_Int(), NULL);
}

expty transA_Getch(FILE *out, A_exp e) {
    return ExpTy(Tr_Getch(), Ty_Int(), NULL);
}

expty transA_Getarray(FILE *out, A_exp e) {
    expty et = transA_Exp(out, e->u.e);
    if (!et || !et->value || et->value->kind != Ty_array) {
        transError(out, e->pos, "Getarray should have an array value!");
        return NULL;
    }
    return ExpTy(Tr_Getarray(et->exp), Ty_Int(), NULL);
}
