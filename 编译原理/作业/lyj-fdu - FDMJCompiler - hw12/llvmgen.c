#include "llvmgen.h"

#define LLVMGEN_DEBUG
#undef LLVMGEN_DEBUG

static const int IR_MAXLEN = 200;

static AS_instrList iList = NULL, last = NULL;
static void emit(AS_instr inst) {
	if (last) {
		last = last->tail = AS_InstrList(inst, NULL);
	} else {
		last = iList = AS_InstrList(inst, NULL);
	}
}

static Temp_tempList TL(Temp_temp t, Temp_tempList tl) {
    return Temp_TempList(t, tl);
}

static Temp_tempList TLS(Temp_tempList a, Temp_tempList b) {
    return Temp_TempListSplice(a, b);
}

static Temp_labelList LL(Temp_label l, Temp_labelList ll) {
    return Temp_LabelList(l, ll);
}

static Temp_temp munchExp(T_exp e, Temp_temp tmp);
static Temp_temp munchBinopExp(T_exp e, Temp_temp tmp);
static Temp_temp munchMemExp(T_exp e, Temp_temp tmp);
static Temp_temp munchTempExp(T_exp e, Temp_temp tmp);
static Temp_temp munchNameExp(T_exp e, Temp_temp tmp);
static Temp_temp munchConstExp(T_exp e, Temp_temp tmp);
static Temp_temp munchCallExp(T_exp e, Temp_temp tmp);
static Temp_temp munchExtCallExp(T_exp e, Temp_temp tmp);

static void munchStm(T_stm s);
static void munchLabelStm(T_stm s);
static void munchJumpStm(T_stm s);
static void munchCjumpStm(T_stm s);
static void munchMoveStm(T_stm s);
static void munchExpStm(T_stm s);
static void munchReturnStm(T_stm s);

static Temp_tempList munchArgs(int sbeg, T_expList args, string *ir);

AS_instrList llvmbody(T_stmList stmList) {
	if (!stmList) return NULL;
	iList = last = NULL;
	for (T_stmList sl = stmList; sl; sl = sl->tail) {
		munchStm(sl->head);
	}
	return iList;
}

AS_instrList llvmbodybeg(Temp_label lbeg) {
    if (!lbeg) return NULL;
	iList = last = NULL;
    Temp_label lstart = Temp_newlabel();
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%s:", Temp_labelstring(lstart));
    emit(AS_Label(ir, lstart));
    ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "br label %%`j0");
    emit(AS_Oper(ir, NULL, NULL, AS_Targets(LL(lbeg, NULL))));
	return iList;
}

AS_instrList llvmprolog(string methodname, Temp_tempList args) {
	if (!methodname) return NULL;
	iList = last = NULL;
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "define i64 @%s(", methodname);
    if (args) {
		int i = 0;
        for (Temp_tempList arg = args; arg; arg = arg->tail, i += 1) {
            if (i != 0) sprintf(ir, "%s, ", ir); 
            sprintf(ir, "%si64 %%`s%d", ir, i);
        }
    }
    sprintf(ir, "%s) {", ir);
    emit(AS_Oper(ir, NULL, args, NULL));
	return iList;
}

AS_instrList llvmepilog(Temp_label lend) {
	if (!lend) return NULL;
	iList = last = NULL;
    // string ir = (string) checked_malloc(IR_MAXLEN);
    // sprintf(ir, "%s:", Temp_labelstring(lend));
    // emit(AS_Label(ir, lend));
    // emit(AS_Oper("ret i64 -1", NULL, NULL, NULL));
    emit(AS_Oper("}", NULL, NULL, NULL));
    return iList;
}

static Temp_temp munchExp(T_exp e, Temp_temp tmp) {
	if (!e) return tmp;
	switch (e->kind) {
	case T_BINOP:
		return munchBinopExp(e, tmp);
	case T_MEM:
		return munchMemExp(e, tmp);
	case T_TEMP:
		return munchTempExp(e, tmp);
	case T_NAME:
		return munchNameExp(e, tmp);
	case T_CONST:
		return munchConstExp(e, tmp);
	case T_CALL:
		return munchCallExp(e, tmp);
	case T_ExtCALL:
		return munchExtCallExp(e, tmp);
	default:
		assert(0);
	}
}

static Temp_temp munchBinopExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    char op[10];
    switch (e->u.BINOP.op) {
    case T_plus:
        sprintf(op, "add");
        break;
    case T_minus:
        sprintf(op, "sub");
        break;
    case T_mul:
        sprintf(op, "mul");
        break;
    case T_div:
        sprintf(op, "sdiv");
        break;
    default:
        assert(0);
    }
    // only "tmpa = tmpb" can use AS_Move
    string ir = NULL;
    if (e->u.BINOP.left->kind == T_CONST && e->u.BINOP.right->kind == T_CONST) {
        // T_Binop(T_binOp, T_Const(int), T_Const(int))
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = %s i64 %d, %d", op, e->u.BINOP.left->u.CONST, e->u.BINOP.right->u.CONST);
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
        return tmp;
    } else if (e->u.BINOP.left->kind == T_CONST) {
        // T_Binop(T_binOp, T_Const(int), T_exp)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = %s i64 %d, %%`s0", op, e->u.BINOP.left->u.CONST);
        Temp_temp tmp1 = munchExp(e->u.BINOP.right, NULL);
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Move(ir, TL(tmp, NULL), TL(tmp1, NULL)));
        return tmp;
    } else if (e->u.BINOP.right->kind == T_CONST) {
        // T_Binop(T_binOp, T_exp, T_Const(int))
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = %s i64 %%`s0, %d", op, e->u.BINOP.right->u.CONST);
        Temp_temp tmp1 = munchExp(e->u.BINOP.left, NULL);
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Move(ir, TL(tmp, NULL), TL(tmp1, NULL)));
        return tmp;
    } else {
        // T_Binop(T_binOp, T_exp, T_exp)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = %s i64 %%`s0, %%`s1", op);
        Temp_temp tmp1 = munchExp(e->u.BINOP.left, NULL);
        Temp_temp tmp2 = munchExp(e->u.BINOP.right, NULL);
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper(ir, TL(tmp, NULL), TL(tmp1, TL(tmp2, NULL)), NULL));
        return tmp;
    }
}

static Temp_temp munchMemExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Mem(T_exp)
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%%`d0 = inttoptr i64 %%`s0 to ptr");
    Temp_temp tmp1 = munchExp(e->u.MEM, NULL);
    Temp_temp t1 = Temp_newtemp();
    emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, NULL), NULL));
    ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%%`d0 = load i64, ptr %%`s0");
    tmp = tmp ? tmp : Temp_newtemp();
    emit(AS_Oper(ir, TL(tmp, NULL), TL(t1, NULL), NULL));
    return tmp;
}

static Temp_temp munchTempExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Temp(Temp_temp)
    if (!tmp) return e->u.TEMP;
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%%`d0 = add i64 %%`s0, 0");
    emit(AS_Move(ir, TL(tmp, NULL), TL(e->u.TEMP, NULL)));
    return tmp;
}

static Temp_temp munchNameExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Name(Temp_label)
    string ir = (string) checked_malloc(IR_MAXLEN);
    tmp = tmp ? tmp : Temp_newtemp();
    sprintf(ir, "%%`d0 = ptrtoint ptr @%s to i64", Temp_labelstring(e->u.NAME));
    emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
	return tmp;
}

static Temp_temp munchConstExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Const(int)
    string ir = (string) checked_malloc(IR_MAXLEN);
    tmp = tmp ? tmp : Temp_newtemp();
    sprintf(ir, "%%`d0 = add i64 %d, 0", e->u.CONST);
    emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
    return tmp;
}

static Temp_temp munchCallExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Call(string, T_Mem(T_exp), T_expList)
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%%`d0 = inttoptr i64 %%`s0 to ptr");
    Temp_temp tmp1 = munchExp(e->u.CALL.obj, NULL);
    Temp_temp t1 = Temp_newtemp();
    emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, NULL), NULL));
    ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%%`d0 = call i64 %%`s0(");
    Temp_tempList args = munchArgs(1, e->u.CALL.args, &ir);
    tmp = tmp ? tmp : Temp_newtemp();
    emit(AS_Oper(ir, TL(tmp, NULL), TL(t1, args), NULL));
    return tmp;
}

static Temp_temp munchExtCallExp(T_exp e, Temp_temp tmp) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    string ir;
    if (strcmp(e->u.ExtCALL.extfun, "malloc") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = call ptr @malloc(");
        Temp_tempList args = munchArgs(0, e->u.ExtCALL.args, &ir);
        Temp_temp t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), args, NULL));
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = ptrtoint ptr %%`s0 to i64");
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper(ir, TL(tmp, NULL), TL(t1, NULL), NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "getint") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = call i64 @getint()");
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "getch") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = call i64 @getch()");
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "getarray") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = inttoptr i64 %%`s0 to ptr");
        Temp_temp tmp1 = munchExp(e->u.ExtCALL.args->head, NULL);
        Temp_temp t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, NULL), NULL));
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = call i64 @getarray(ptr %%`s0)");
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper(ir, TL(tmp, NULL), TL(t1, NULL), NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "putint") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "call void @putint(");
        Temp_tempList args = munchArgs(0, e->u.ExtCALL.args, &ir);
        emit(AS_Oper(ir, NULL, args, NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "putch") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "call void @putch(");
        Temp_tempList args = munchArgs(0, e->u.ExtCALL.args, &ir);
        emit(AS_Oper(ir, NULL, args, NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "putarray") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = inttoptr i64 %%`s0 to ptr");
        Temp_temp tmp2 = munchExp(e->u.ExtCALL.args->tail->head, NULL);
        Temp_temp t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), TL(tmp2, NULL), NULL));
        T_exp pos = e->u.ExtCALL.args->head;
        if (pos->kind == T_CONST) {
            ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "call void @putarray(i64 %d, ptr %%`s0)", pos->u.CONST);
            emit(AS_Oper(ir, NULL, TL(t1, NULL), NULL));
        } else {
            ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "call void @putarray(i64 %%`s0, ptr %%`s1)");
            Temp_temp tmp1 = munchExp(pos, NULL);
            emit(AS_Oper(ir, NULL, TL(tmp1, TL(t1, NULL)), NULL));
        }
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "starttime") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "call void @starttime()");
        emit(AS_Oper(ir, NULL, NULL, NULL));
        return tmp;
    } else if (strcmp(e->u.ExtCALL.extfun, "stoptime") == 0) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "call void @stoptime()");
        emit(AS_Oper(ir, NULL, NULL, NULL));
        return tmp;
    } else {
        // TODO: other libsys extcall...
        assert(0);
    }
}

static void munchStm(T_stm s){
	if (!s) return;
	switch (s->kind) {
	case T_LABEL:
		munchLabelStm(s);
        return;
	case T_JUMP:
		munchJumpStm(s);
        return;
	case T_CJUMP:
		munchCjumpStm(s);
        return;
	case T_MOVE:
		munchMoveStm(s);
        return;
	case T_EXP:
		munchExpStm(s);
        return;
	case T_RETURN:
		munchReturnStm(s);
        return;
	default:
		assert(0);
	}
}

static void munchLabelStm(T_stm s){
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%s:", Temp_labelstring(s->u.LABEL));
    emit(AS_Label(ir, s->u.LABEL));
}

static void munchJumpStm(T_stm s){
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "br label %%`j0");
    emit(AS_Oper(ir, NULL, NULL, AS_Targets(LL(s->u.JUMP.jump, NULL))));
}

static void munchCjumpStm(T_stm s){
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    char cnd[10];
    switch (s->u.CJUMP.op) {
    case T_eq:
        sprintf(cnd, "eq");
        break;
    case T_ne:
        sprintf(cnd, "ne");
        break;
    case T_lt:
    case T_ult:
        sprintf(cnd, "slt");
        break;
    case T_gt:
    case T_ugt:
        sprintf(cnd, "sgt");
        break;
    case T_le:
    case T_ule:
        sprintf(cnd, "sle");
        break;
    case T_ge:
    case T_uge:
        sprintf(cnd, "sge");
        break;
    default:
        assert(0);
    }
    Temp_temp t1;
    string ir = NULL;
    if (s->u.CJUMP.left->kind == T_CONST && s->u.CJUMP.right->kind == T_CONST) {
        // T_Cjump(T_relOp, T_Const(int), T_Const(int), Temp_label, Temp_label)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = icmp %s i64 %d, %d", cnd, s->u.CJUMP.left->u.CONST, s->u.CJUMP.right->u.CONST);
        t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), NULL, NULL));
    } else if (s->u.CJUMP.left->kind == T_CONST) {
        // T_Cjump(T_relOp, T_Const(int), T_exp, Temp_label, Temp_label)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = icmp %s i64 %d, %%`s0", cnd, s->u.CJUMP.left->u.CONST);
        Temp_temp tmp1 = munchExp(s->u.CJUMP.right, NULL);
        t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, NULL), NULL));
    } else if (s->u.CJUMP.right->kind == T_CONST) {
        // T_Cjump(T_relOp, T_exp, T_Const(int), Temp_label, Temp_label)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = icmp %s i64 %%`s0, %d", cnd, s->u.CJUMP.right->u.CONST);
        Temp_temp tmp1 = munchExp(s->u.CJUMP.left, NULL);
        t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, NULL), NULL));
    } else {
        // T_Cjump(T_relOp, T_exp, T_exp, Temp_label, Temp_label)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = icmp %s i64 %%`s0, %%`s1", cnd);
        Temp_temp tmp1 = munchExp(s->u.CJUMP.left, NULL);
        Temp_temp tmp2 = munchExp(s->u.CJUMP.right, NULL);
        t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, TL(tmp2, NULL)), NULL));
    }
    ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "br i1 %%`s0, label %%`j0, label %%`j1");
    emit(AS_Oper(ir, NULL, TL(t1, NULL), AS_Targets(LL(s->u.CJUMP.t, LL(s->u.CJUMP.f, NULL)))));
}

static void munchMoveStm(T_stm s){
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    string ir = NULL;
    if (s->u.MOVE.dst->kind == T_MEM) {
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "%%`d0 = inttoptr i64 %%`s0 to ptr");
        Temp_temp tmp1 = munchExp(s->u.MOVE.dst->u.MEM, NULL);
        Temp_temp t1 = Temp_newtemp();
        emit(AS_Oper(ir, TL(t1, NULL), TL(tmp1, NULL), NULL));
        if (s->u.MOVE.src->kind == T_CONST) {
            // T_Move(T_Mem(T_exp), T_Const(int))
            ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "store i64 %d, ptr %%`s0", s->u.MOVE.src->u.CONST);
            emit(AS_Oper(ir, NULL, TL(t1, NULL), NULL));
        } else {
            // T_Move(T_Mem(T_exp), T_exp)
            ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "store i64 %%`s0, ptr %%`s1");
            Temp_temp tmp2 = munchExp(s->u.MOVE.src, NULL);
            emit(AS_Oper(ir, NULL, TL(tmp2, TL(t1, NULL)), NULL));
        }
    } else {
        // T_Move(T_exp, T_exp)
        Temp_temp tmp = munchExp(s->u.MOVE.dst, NULL);
        munchExp(s->u.MOVE.src, tmp);
    }
}

static void munchExpStm(T_stm s){
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    if (s->u.EXP->kind == T_CONST) {
        // T_Exp(T_Const(int))
        return;
    } else {
        // T_Exp(T_exp)
        munchExp(s->u.EXP, NULL);
    }
}

static void munchReturnStm(T_stm s){
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    string ir = NULL;
    if (s->u.EXP->kind == T_CONST) {
        // T_Return(T_Const(int))
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "ret i64 %d", s->u.EXP->u.CONST);
        emit(AS_Oper(ir, NULL, NULL, NULL));
    } else {
        // T_Return(T_exp)
        ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "ret i64 %%`s0");
        Temp_temp tmp1 = munchExp(s->u.EXP, NULL);
        emit(AS_Oper(ir, NULL, TL(tmp1, NULL), NULL));
    }
}

static Temp_tempList munchArgs(int sbeg, T_expList args, string *ir) {
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s %s\n", __func__, *ir);
    fflush(stdout);
#endif
    if (!args) return NULL;
    Temp_tempList ans = NULL;
    // int i = sbeg;
    // for (T_expList arg = args; arg; arg = arg->tail, i += 1) {
    //     if (i != sbeg) sprintf(*ir, "%s, ", *ir);
    //     sprintf(*ir, "%si64 %%`s%d", *ir, i);
    //     ans = TLS(ans, TL(munchExp(arg->head, NULL), NULL));
    // }
    int s = sbeg, i = sbeg;
    for (T_expList arg = args; arg; arg = arg->tail, i += 1) {
        if (i != sbeg) sprintf(*ir, "%s, ", *ir);
        if (arg->head->kind == T_CONST) {
            sprintf(*ir, "%si64 %d", *ir, arg->head->u.CONST);
        } else {
            sprintf(*ir, "%si64 %%`s%d", *ir, s);
            ans = TLS(ans, TL(munchExp(arg->head, NULL), NULL));
            s += 1;
        }
    }
    sprintf(*ir, "%s)", *ir);
#ifdef LLVMGEN_DEBUG
    fprintf(stdout, "%s\n", *ir);
    fflush(stdout);
#endif
    return ans;
}
