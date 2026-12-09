#include <stdio.h>
#include "translate.h"

/* debug */

#define TR_DEBUG
#undef TR_DEBUG // comment it if debug

/* patchList */

typedef struct patchList_ *patchList;
struct patchList_ {
    Temp_label *head;
    patchList tail;
};

static patchList PatchList(Temp_label *head, patchList tail) {
    patchList p = checked_malloc(sizeof(*p));
    p->head = head;
    p->tail = tail;
    return p;
}

void doPatch(patchList pl, Temp_label tl) {
    for (; pl; pl = pl->tail)
        *(pl->head) = tl;
}

patchList joinPatch(patchList first, patchList second) {
    if (!first) return second;
    if (!second) return first;
    patchList tmp = first;
    while (tmp->tail) tmp = tmp->tail;
    tmp->tail = second;
    return first;
}

/* Tr_exp */

typedef struct Cx_ *Cx;

struct Cx_ {
    patchList trues;
    patchList falses;
    T_stm stm;
};

struct Tr_exp_ {
    enum  {Tr_ex, Tr_nx, Tr_cx} kind;
    union {
        T_exp ex;
        T_stm nx;
        Cx cx;
    } u;
};

static Tr_exp Tr_Ex(T_exp ex) {
    Tr_exp exp = checked_malloc(sizeof(*exp));
    exp->kind = Tr_ex;
    exp->u.ex = ex;
    return exp;
}

static Tr_exp Tr_Nx(T_stm nx) {
    Tr_exp exp = checked_malloc(sizeof(*exp));
    exp->kind = Tr_nx;
    exp->u.nx = nx;
    return exp;
}

static Tr_exp Tr_Cx(patchList trues, patchList falses, T_stm stm) {
    Tr_exp exp = checked_malloc(sizeof(*exp));
    exp->kind = Tr_cx;
    exp->u.cx = checked_malloc(sizeof(*(exp->u.cx)));
    exp->u.cx->trues = trues;
    exp->u.cx->falses = falses;
    exp->u.cx->stm = stm;
    return exp;
}

static T_exp unEx(Tr_exp exp) {
    if (!exp) return NULL;
    switch (exp->kind) {
    case Tr_ex:
        return exp->u.ex;
    case Tr_cx: {
        Temp_temp r = Temp_newtemp();
        Temp_label t = Temp_newlabel();
        Temp_label f = Temp_newlabel();
        Temp_label e = Temp_newlabel();
        doPatch(exp->u.cx->trues, t);
        doPatch(exp->u.cx->falses, f);
        return
        T_Eseq(
        T_Seq(exp->u.cx->stm,
        T_Seq(T_Label(t),
        T_Seq(T_Move(T_Temp(r), T_Const(1)),
        T_Seq(T_Jump(e),
        T_Seq(T_Label(f),
        T_Seq(T_Move(T_Temp(r), T_Const(0)), 
        T_Label(e))))))),
        T_Temp(r));
    }
    case Tr_nx:
        return T_Eseq(exp->u.nx, T_Const(0));
    default:
        assert(0);
    }
}

static T_stm unNx(Tr_exp exp) {
    if (!exp) return NULL;
    switch (exp->kind) {
    case Tr_ex:
        return T_Exp(exp->u.ex);
    case Tr_cx: {
        Temp_temp r = Temp_newtemp();
        Temp_label t = Temp_newlabel();
        Temp_label f = Temp_newlabel();
        Temp_label e = Temp_newlabel();
        doPatch(exp->u.cx->trues, t);
        doPatch(exp->u.cx->falses, f);
        return
        T_Seq(exp->u.cx->stm,
        T_Seq(T_Label(t), 
        T_Seq(T_Move(T_Temp(r), T_Const(1)),
        T_Seq(T_Jump(e),
        T_Seq(T_Label(f),
        T_Seq(T_Move(T_Temp(r), T_Const(0)),
        T_Seq(T_Label(e),
        T_Exp(T_Temp(r)))))))));
    }
    case Tr_nx:
        return exp->u.nx;
    default:
        assert(0);
    }
}

static Cx unCx(Tr_exp exp) {
    if (!exp) return NULL;
    switch (exp->kind) {
    case Tr_ex: {
        T_stm stm = T_Cjump(T_ne, unEx(exp), T_Const(0), NULL, NULL);
        patchList trues = PatchList(&stm->u.CJUMP.t, NULL);
        patchList falses = PatchList(&stm->u.CJUMP.f, NULL);
        Tr_exp cx = Tr_Cx(trues, falses, stm);
        return cx->u.cx;
    }
    case Tr_cx:
        return exp->u.cx;
    default:
        assert(0);
    }
}

/* Tr_expList */

struct Tr_expList_ {
    Tr_exp head;
    Tr_expList tail;
};

static int getExpListSize(Tr_expList el) {
    int size = 0;
    while (el) {
        size += 1;
        el = el->tail;
    }
    return size;
}

/* utils */

static const int ARCH_SIZE = 8;

static T_exp mulArchSize(T_exp size) {
    if (size->kind == T_CONST) {
        return T_Const(size->u.CONST * ARCH_SIZE);
    } else {
        return T_Binop(T_mul, size, T_Const(ARCH_SIZE));
    }
}

static T_exp allocMem(T_exp size) {
    return T_ExtCall("malloc", T_ExpList(mulArchSize(size), NULL));
}

static T_exp allocArrMem(T_exp size) {
    if (size->kind == T_CONST) {
        return allocMem(T_Const(size->u.CONST + 1));
    } else {
        return allocMem(T_Binop(T_plus, size, T_Const(1)));
    }
}

static T_exp allocClassMem(T_exp size) {
    return allocMem(size);
}

static T_exp movePtr(T_exp ptr, T_exp offset) {
    if (offset->kind == T_CONST && offset->u.CONST == 0) {
        return ptr;
    } else {
        return T_Binop(T_plus, ptr, mulArchSize(offset));
    }
}

static T_exp getMem(T_exp ptr, T_exp offset) {
    return T_Mem(movePtr(ptr, offset));
}

static T_exp getArrLenMem(T_exp arr) {
    return getMem(arr, T_Const(-1));
}

static T_exp getArrPosMem(T_exp arr, T_exp pos) {
    return getMem(arr, pos);
}

static T_exp getClassPosMem(T_exp clazz, T_exp pos) {
    return getMem(clazz, pos);
}

static T_exp extractThis(T_exp exp) {
    T_exp latter = exp;
    while (latter->kind == T_ESEQ) {
        latter = latter->u.ESEQ.exp;
    }
    return latter;
}

/* translate */

// methods

T_funcDeclList Tr_FuncDeclList(T_funcDecl fd, T_funcDeclList fdl) {
    if (!fd) return fdl;
    return T_FuncDeclList(fd, fdl);
}

T_funcDeclList Tr_ChainFuncDeclList(T_funcDeclList first, T_funcDeclList second) {
	if (!first) return second;
	if (!second) return first;
	T_funcDeclList tmp = first;
	while (tmp->tail) tmp = tmp->tail;
	tmp->tail = second;
	return first;
}

T_funcDecl Tr_MainMethod(Tr_exp vdl, Tr_exp sl) {
    return T_FuncDecl("main", NULL, unNx(Tr_StmList(vdl, sl)));
}

T_funcDecl Tr_ClassMethod(string name, Temp_tempList paras, Tr_exp vdl, Tr_exp sl) {
    return T_FuncDecl(name, paras, unNx(Tr_StmList(vdl, sl)));
}

// stms

Tr_exp Tr_StmList(Tr_exp head, Tr_exp tail) {
    if (!head) return tail;
    if (!tail) return head;
    return Tr_Nx(T_Seq(unNx(head), unNx(tail)));
}

Tr_exp Tr_IfStm(Tr_exp test, Tr_exp then, Tr_exp elsee) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_IfStm...\n");
    fflush(stdout);
#endif
    // convert test to cx
    Cx testcx = unCx(test);
    // return
    if (then) {
        // patch test
        Temp_label iftrue = Temp_newlabel();
        Temp_label iffalse = Temp_newlabel();
        doPatch(testcx->trues, iftrue);
        doPatch(testcx->falses, iffalse);
        if (elsee) { // if ... else ...
            Temp_label ifend = Temp_newlabel();
            return
            Tr_Nx(
            T_Seq(testcx->stm,
            T_Seq(T_Label(iftrue),
            T_Seq(unNx(then),
            T_Seq(T_Jump(ifend),
            T_Seq(T_Label(iffalse),
            T_Seq(unNx(elsee),
            T_Label(ifend))))))));
        } else { // if ...
            return
            Tr_Nx(
            T_Seq(testcx->stm,
            T_Seq(T_Label(iftrue),
            T_Seq(unNx(then),
            T_Label(iffalse)))));
        }
    } else {
        if (elsee) { // if else ...
            Temp_label iftrue = Temp_newlabel();
            Temp_label iffalse = Temp_newlabel();
            doPatch(testcx->trues, iftrue);
            doPatch(testcx->falses, iffalse);
            return
            Tr_Nx(
            T_Seq(testcx->stm,
            T_Seq(T_Label(iffalse),
            T_Seq(unNx(elsee),
            T_Label(iftrue)))));
        } else { // if else
            Temp_label ifend = Temp_newlabel();
            doPatch(testcx->trues, ifend);
            doPatch(testcx->falses, ifend);
            return Tr_Nx(T_Seq(testcx->stm, T_Label(ifend)));
        }
    } 
}

Tr_exp Tr_WhileStm(Tr_exp test, Tr_exp loop, Temp_label whiletest, Temp_label whileend) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_WhileStm...\n");
    fflush(stdout);
#endif
    // convert test to cx
    Cx testcx = unCx(test);
    // patch test
    doPatch(testcx->falses, whileend);
    // return
    if (loop) { // while(...) ...
        Temp_label whileloop = Temp_newlabel();
        doPatch(testcx->trues, whileloop);
        return
        Tr_Nx(
        T_Seq(T_Label(whiletest),
        T_Seq(testcx->stm,
        T_Seq(T_Label(whileloop),
        T_Seq(unNx(loop),
        T_Seq(T_Jump(whiletest), 
        T_Label(whileend)))))));
    } else { // while(...) ;
        doPatch(testcx->trues, whiletest);
        return
        Tr_Nx(
        T_Seq(T_Label(whiletest),
        T_Seq(testcx->stm, 
        T_Label(whileend))));
    }
}

Tr_exp Tr_AssignStm(Tr_exp location, Tr_exp value) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_AssignStm...\n");
    fflush(stdout);
#endif
    return Tr_Nx(T_Move(unEx(location), unEx(value)));
}

Tr_exp Tr_ArrayInit(Tr_exp arr, Tr_expList init) {
    int size = getExpListSize(init);
    if (size == 0) return NULL;
    T_exp temp = T_Temp(Temp_newtemp());
    T_stm inits = T_Move(temp, movePtr(allocArrMem(T_Const(size)), T_Const(1)));
    inits = T_Seq(inits, T_Move(getArrLenMem(temp), T_Const(size)));
    for (int i = 0; i < size; i++) {
        inits = T_Seq(inits, T_Move(getArrPosMem(temp, T_Const(i)), unEx(init->head)));
        init = init->tail;
    }
    return Tr_Nx(T_Seq(inits, T_Move(unEx(arr), temp)));
}

Tr_exp Tr_CallStm(string meth, Tr_exp clazz, Tr_exp thiz, Tr_expList el) {
    return Tr_Nx(unNx(Tr_CallExp(meth, clazz, thiz, el)));
}

Tr_exp Tr_Continue(Temp_label whiletest) {
    return Tr_Nx(T_Jump(whiletest));
}

Tr_exp Tr_Break(Temp_label whileend) {
    return Tr_Nx(T_Jump(whileend));
}

Tr_exp Tr_Return(Tr_exp ret) {
    return Tr_Nx(T_Return(unEx(ret)));
}

Tr_exp Tr_Putint(Tr_exp exp) {
    return Tr_Nx(T_Exp(T_ExtCall("putint", T_ExpList(unEx(exp), NULL))));
}

Tr_exp Tr_Putch(Tr_exp exp) {
    return Tr_Nx(T_Exp(T_ExtCall("putch", T_ExpList(unEx(exp), NULL))));
}

Tr_exp Tr_Putarray(Tr_exp pos, Tr_exp arr) {
    return Tr_Nx(T_Exp(T_ExtCall("putarray", T_ExpList(unEx(pos), T_ExpList(unEx(arr), NULL)))));
}

Tr_exp Tr_Starttime() {
    return Tr_Nx(T_Exp(T_ExtCall("starttime", NULL)));
}

Tr_exp Tr_Stoptime() {
    return Tr_Nx(T_Exp(T_ExtCall("stoptime", NULL)));
}

// exps

Tr_expList Tr_ExpList(Tr_exp head, Tr_expList tail) {
    Tr_expList el = checked_malloc(sizeof(*el));
    el->head = head;
    el->tail = tail;
    return el;
}

Tr_exp Tr_arOpExp(T_binOp op, Tr_exp left, Tr_exp right) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_arOpExp...\n");
    fflush(stdout);
#endif
    return Tr_Ex(T_Binop(op, unEx(left), unEx(right)));
}

Tr_exp Tr_condOpExp(T_relOp op, Tr_exp left, Tr_exp right) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_condOpExp...\n");
    fflush(stdout);
#endif
    T_stm stm = T_Cjump(op, unEx(left), unEx(right), NULL, NULL);
    patchList trues = PatchList(&stm->u.CJUMP.t, NULL);
    patchList falses = PatchList(&stm->u.CJUMP.f, NULL);
    return Tr_Cx(trues, falses, stm);
}

Tr_exp Tr_andExp(Tr_exp left, Tr_exp right) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_andExp...\n");
    fflush(stdout);
#endif
    Cx leftcx = unCx(left);
    Cx rightcx = unCx(right);
    Temp_label next = Temp_newlabel();
    doPatch(leftcx->trues, next);
    patchList t = rightcx->trues;
    patchList f = joinPatch(leftcx->falses, rightcx->falses);
    T_stm stm = T_Seq(leftcx->stm, T_Seq(T_Label(next), rightcx->stm));
    return Tr_Cx(t, f, stm);
}

Tr_exp Tr_orExp(Tr_exp left, Tr_exp right) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_orExp...\n");
    fflush(stdout);
#endif
    Cx leftcx = unCx(left);
    Cx rightcx = unCx(right);
    Temp_label next = Temp_newlabel();
    doPatch(leftcx->falses, next);
    patchList t = joinPatch(leftcx->trues, rightcx->trues);
    patchList f = rightcx->falses;
    T_stm stm = T_Seq(leftcx->stm, T_Seq(T_Label(next), rightcx->stm));
    return Tr_Cx(t, f, stm);
}

Tr_exp Tr_OpExp(A_binop oper, Tr_exp left, Tr_exp right) {
    switch (oper) {
    case A_plus:
        return Tr_arOpExp(T_plus, left, right);
    case A_minus:
        return Tr_arOpExp(T_minus, left, right);
    case A_times:
        return Tr_arOpExp(T_mul, left, right);
    case A_div:
        return Tr_arOpExp(T_div, left, right);
    case A_less:
        return Tr_condOpExp(T_lt, left, right);
    case A_le:
        return Tr_condOpExp(T_le, left, right);
    case A_greater:
        return Tr_condOpExp(T_gt, left, right);
    case A_ge:
        return Tr_condOpExp(T_ge, left, right);
    case A_eq:
        return Tr_condOpExp(T_eq, left, right);
    case A_ne:
        return Tr_condOpExp(T_ne, left, right);
    case A_and:
        return Tr_andExp(left, right);
    case A_or:
        return Tr_orExp(left, right);
    default:
        assert(0);
    }
}

Tr_exp Tr_ArrayExp(Tr_exp arr, Tr_exp pos) {
    return Tr_Ex(getArrPosMem(unEx(arr), unEx(pos)));
}

Tr_exp Tr_CallExp(string meth, Tr_exp clazz, Tr_exp thiz, Tr_expList el) {
	T_expList l = T_ExpList(extractThis(unEx(thiz)), NULL);
	T_expList tmp = l;
	while (el != NULL) {
		tmp->tail = T_ExpList(unEx(el->head), NULL);
		tmp = tmp->tail;
		el = el->tail;
	}
	return Tr_Ex(T_Call(meth, unEx(clazz), l));
}

Tr_exp Tr_ClassVarExp(Tr_exp clazz, Tr_exp offset) {
    return Tr_Ex(getClassPosMem(unEx(clazz), unEx(offset)));
}

Tr_exp Tr_ClassMethExp(Tr_exp clazz, Tr_exp offset) {
	return Tr_Ex(getClassPosMem(unEx(clazz), unEx(offset)));
}

Tr_exp Tr_ClassMethLabel(Temp_label label) {
	return Tr_Ex(T_Name(label));
}

Tr_exp Tr_BoolConst(bool b) {
    if (b) return Tr_Ex(T_Const(1));
    return Tr_Ex(T_Const(0));
}

Tr_exp Tr_NumConst(int num) {
    return Tr_Ex(T_Const(num));
}

Tr_exp Tr_LengthExp(Tr_exp arr) {
    return Tr_Ex(getArrLenMem(unEx(arr)));
}

Tr_exp Tr_IdExp(Temp_temp tmp) {
    return Tr_Ex(T_Temp(tmp));
}

Tr_exp Tr_ThisExp(Temp_temp tmp) {
    return Tr_Ex(T_Temp(tmp));
}

Tr_exp Tr_NewIntArrExp(Tr_exp size) {
    T_exp size_exp = unEx(size);
    if (size_exp->kind == T_CONST) {
        T_exp arrtmp = T_Temp(Temp_newtemp());
        return
        Tr_Ex(
        T_Eseq(
        T_Seq(T_Move(arrtmp, movePtr(allocArrMem(size_exp), T_Const(1))),
        T_Move(getArrLenMem(arrtmp), size_exp)),
        arrtmp));
    } else {
        T_exp sizetmp = T_Temp(Temp_newtemp()), arrtmp = T_Temp(Temp_newtemp());
        return
        Tr_Ex(
        T_Eseq(
        T_Seq(T_Move(sizetmp, size_exp),
        T_Seq(T_Move(arrtmp, movePtr(allocArrMem(sizetmp), T_Const(1))),
        T_Move(getArrLenMem(arrtmp), sizetmp))),
        arrtmp));
    }
}

Tr_exp Tr_NewObjExp(Tr_exp size) {
    return Tr_Ex(allocClassMem(unEx(size)));
}

Tr_exp Tr_NotExp(Tr_exp exp) {
#ifdef TR_DEBUG
    fprintf(stdout, "Tr_NotExp...\n");
    fflush(stdout);
#endif
    Cx expcx = unCx(exp);
    return Tr_Cx(expcx->falses, expcx->trues, expcx->stm);
}

Tr_exp Tr_MinusExp(Tr_exp exp) {
    return Tr_Ex(T_Binop(T_minus, T_Const(0), unEx(exp)));
}

Tr_exp Tr_EscExp(Tr_exp stm, Tr_exp exp) {
    return Tr_Ex(T_Eseq(unNx(stm), unEx(exp)));
}

Tr_exp Tr_Getint() {
    return Tr_Ex(T_ExtCall("getint", NULL));
}

Tr_exp Tr_Getch() {
    return Tr_Ex(T_ExtCall("getch", NULL));
}

Tr_exp Tr_Getarray(Tr_exp arr) {
    return Tr_Ex(T_ExtCall("getarray", T_ExpList(unEx(arr), NULL)));
}
