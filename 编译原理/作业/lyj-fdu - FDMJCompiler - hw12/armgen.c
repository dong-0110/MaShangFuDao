#include "armgen.h"

#define ARMGEN_DEBUG
#undef  ARMGEN_DEBUG

static const int IR_MAXLEN = 200;
static const int ARCH_SIZE = 4;
static const int ARG_REGNUM = 4;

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

static int args_length(T_expList args);
static Temp_tempList munchArgs_send(T_expList args);
static void munchArgs_recv(Temp_tempList args);

static Temp_temp return_temp; // for lr (r14)
static Temp_temp callee_saved_temp[11]; // for r4-r10

AS_instrList armprolog(string methodname, Temp_tempList args) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
	if (!methodname) return NULL;
	iList = last = NULL;
    // necessary info
    emit(AS_Oper(".balign 4", NULL, NULL, NULL));
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, ".global %s", methodname);
    emit(AS_Oper(ir, NULL, NULL, NULL));
    emit(AS_Oper(".section .text", NULL, NULL, NULL));
    ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "%s:", methodname);
    emit(AS_Oper(ir, TLS(TL(lr(), caller_saved()), callee_saved()), NULL, NULL));
    // push fp to the stack
    emit(AS_Oper("\tpush {fp}", NULL, NULL, NULL));
    emit(AS_Oper("\tmov fp, sp", NULL, NULL, NULL));
    // save callee-saved registers
    for (int i = 4; i <= 10; i++) {
        callee_saved_temp[i] = Temp_newtemp();
        emit(AS_Oper("\tmov `d0, `s0", TL(callee_saved_temp[i], NULL), TL(r(i), NULL), NULL));
    }
    // receive args
    munchArgs_recv(args);
    // move lr to a new return_temp
    return_temp = Temp_newtemp();
    emit(AS_Oper("\tmov `d0, `s0", TL(return_temp, NULL), TL(lr(), NULL), NULL));
    return iList;
}

AS_instrList armbody(T_stmList stmList) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
	if (!stmList) return NULL;
	iList = last = NULL;
	for (T_stmList sl = stmList; sl; sl = sl->tail) {
		munchStm(sl->head);
	}
	return iList;
}

AS_instrList armepilog(Temp_label lend) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
	if (!lend) return NULL;
	iList = last = NULL;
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
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Binop(T_binOp, T_exp, T_exp)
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
    Temp_temp tmp1 = munchExp(e->u.BINOP.left, NULL);
    Temp_temp tmp2raw = munchExp(e->u.BINOP.right, NULL);
    Temp_temp tmp2 = tmp2raw;
    if (strcmp(op, "mul") == 0 || strcmp(op, "sdiv") == 0) {
        if (tmp == tmp1 && tmp == tmp2raw) {
            tmp2 = Temp_newtemp();
            emit(AS_Move("\tmov `d0, `s0", TL(tmp2, NULL), TL(tmp2raw, NULL)));
        }
    }
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "\t%s `d0, `s0, `s1", op);
    tmp = tmp ? tmp : Temp_newtemp();
    emit(AS_Oper(ir, TL(tmp, NULL), TL(tmp1, TL(tmp2, NULL)), NULL));
    return tmp;
}

static Temp_temp munchMemExp(T_exp e, Temp_temp tmp) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Mem(T_exp)
    Temp_temp tmp1 = munchExp(e->u.MEM, NULL);
    tmp = tmp ? tmp : Temp_newtemp();
    emit(AS_Oper("\tldr `d0, [`s0]", TL(tmp, NULL), TL(tmp1, NULL), NULL));
    return tmp;
}

static Temp_temp munchTempExp(T_exp e, Temp_temp tmp) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Temp(Temp_temp)
    if (!tmp) return e->u.TEMP;
    emit(AS_Move("\tmov `d0, `s0", TL(tmp, NULL), TL(e->u.TEMP, NULL)));
    return tmp;
}

static Temp_temp munchNameExp(T_exp e, Temp_temp tmp) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Name(Temp_label)
    string ir = (string) checked_malloc(IR_MAXLEN);
    tmp = tmp ? tmp : Temp_newtemp();
    sprintf(ir, "\tldr `d0, =%s", Temp_labelstring(e->u.NAME));
    emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
	return tmp;
}

static Temp_temp munchConstExp(T_exp e, Temp_temp tmp) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Const(int)
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "\tmov `d0, #%d", e->u.CONST);
    tmp = tmp ? tmp : Temp_newtemp();
    emit(AS_Oper(ir, TL(tmp, NULL), NULL, NULL));
    return tmp;
}

static Temp_temp munchCallExp(T_exp e, Temp_temp tmp) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // T_Call(string, T_Mem(T_exp), T_expList)
    int len = args_length(e->u.CALL.args);
    // send args
    Temp_tempList rs = munchArgs_send(e->u.CALL.args);
    if (len > 0) {
        if (len < ARG_REGNUM) {
            string ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "\tsub sp, sp, #%d", len * ARCH_SIZE);
            emit(AS_Oper(ir, NULL, NULL, NULL));
        } else {
            string ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "\tsub sp, sp, #%d", ARG_REGNUM * ARCH_SIZE);
            emit(AS_Oper(ir, NULL, NULL, NULL));
        }
    }
    // use bl or blx to call the function
    Temp_temp tmp1 = munchExp(e->u.CALL.obj, NULL);
    emit(AS_Oper("\tblx `s0", TL(lr(), caller_saved()), TL(tmp1, rs), NULL));
    // restore sp
    if (len > 0) {
        string ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "\tadd sp, sp, #%d", len * 4);
        emit(AS_Oper(ir, NULL, NULL, NULL));
    }
    // move return value from r0 if returns
    tmp = tmp ? tmp : Temp_newtemp();
    emit(AS_Oper("\tmov `d0, `s0", TL(tmp, NULL), TL(r(0), NULL), NULL));
    return tmp;
}

static Temp_temp munchExtCallExp(T_exp e, Temp_temp tmp) {
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    int len = args_length(e->u.ExtCALL.args);
    // send args
    Temp_tempList rs = munchArgs_send(e->u.ExtCALL.args);
    if (len > 0) {
        if (len < ARG_REGNUM) {
            string ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "\tsub sp, sp, #%d", len * ARCH_SIZE);
            emit(AS_Oper(ir, NULL, NULL, NULL));
        } else {
            string ir = (string) checked_malloc(IR_MAXLEN);
            sprintf(ir, "\tsub sp, sp, #%d", ARG_REGNUM * ARCH_SIZE);
            emit(AS_Oper(ir, NULL, NULL, NULL));
        }
    }
    // use bl or blx to call the function
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "\tbl %s", e->u.ExtCALL.extfun);
    emit(AS_Oper(ir, TL(lr(), caller_saved()), rs, NULL));
    // restore sp
    if (len > 0) {
        string ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "\tadd sp, sp, #%d", len * 4);
        emit(AS_Oper(ir, NULL, NULL, NULL));
    }
    // move return value from r0 if returns
    if (strcmp(e->u.ExtCALL.extfun, "malloc") == 0 
        || strcmp(e->u.ExtCALL.extfun, "getint") == 0
        || strcmp(e->u.ExtCALL.extfun, "getch") == 0
        || strcmp(e->u.ExtCALL.extfun, "getarray") == 0 
    ) {
        tmp = tmp ? tmp : Temp_newtemp();
        emit(AS_Oper("\tmov `d0, `s0", TL(tmp, NULL), TL(r(0), NULL), NULL));
    }
    return tmp;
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
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, ".%s:", Temp_labelstring(s->u.LABEL));
    emit(AS_Label(ir, s->u.LABEL));
}

static void munchJumpStm(T_stm s){
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    emit(AS_Oper("\tb .`j0", NULL, NULL, AS_Targets(LL(s->u.JUMP.jump, NULL))));
}

static void munchCjumpStm(T_stm s){
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    char cnd[10];
    switch (s->u.CJUMP.op) {
    case T_eq:
        sprintf(cnd, "beq");
        break;
    case T_ne:
        sprintf(cnd, "bne");
        break;
    case T_lt:
    case T_ult:
        sprintf(cnd, "blt");
        break;
    case T_gt:
    case T_ugt:
        sprintf(cnd, "bgt");
        break;
    case T_le:
    case T_ule:
        sprintf(cnd, "ble");
        break;
    case T_ge:
    case T_uge:
        sprintf(cnd, "bge");
        break;
    default:
        assert(0);
    }
    Temp_temp tmp1 = munchExp(s->u.CJUMP.left, NULL);
    Temp_temp tmp2 = munchExp(s->u.CJUMP.right, NULL);
    emit(AS_Oper("\tcmp `s0, `s1", NULL, TL(tmp1, TL(tmp2, NULL)), NULL));
    string ir = (string) checked_malloc(IR_MAXLEN);
    sprintf(ir, "\t%s .`j0", cnd);
    emit(AS_Oper(ir, NULL, NULL, AS_Targets(LL(s->u.CJUMP.t, LL(s->u.CJUMP.f, NULL)))));
}

static void munchMoveStm(T_stm s){
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    if (s->u.MOVE.dst->kind == T_MEM) {
        // T_Move(T_Mem(T_exp), T_exp)
        Temp_temp tmp1 = munchExp(s->u.MOVE.dst->u.MEM, NULL);
        Temp_temp tmp2 = munchExp(s->u.MOVE.src, NULL);
        emit(AS_Oper("\tstr `s0, [`s1]", NULL, TL(tmp2, TL(tmp1, NULL)), NULL));
    } else {
        // T_Move(T_exp, T_exp)
        Temp_temp tmp1 = munchExp(s->u.MOVE.dst, NULL);
        munchExp(s->u.MOVE.src, tmp1);
    }
}

static void munchExpStm(T_stm s){
#ifdef ARMGEN_DEBUG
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
#ifdef ARMGEN_DEBUG
    fprintf(stdout, "%s\n", __func__);
    fflush(stdout);
#endif
    // restore callee-saved registers
    for (int i = 4; i <= 10; i++) {
        emit(AS_Oper("\tmov `d0, `s0", TL(r(i), NULL), TL(callee_saved_temp[i], NULL), NULL));
    }
    // move return parameter to r0
    Temp_temp tmp1 = munchExp(s->u.EXP, NULL);
    emit(AS_Oper("\tmov `d0, `s0", TL(r(0), NULL), TL(tmp1, NULL), NULL));
    // restore sp and fp of the previous frame
    emit(AS_Oper("\tmov sp, fp", NULL, NULL, NULL));
    emit(AS_Oper("\tpop {fp}", NULL, NULL, NULL));
    // use bx return_temp to return
    emit(AS_Oper("\tbx `s0", NULL, TL(return_temp, TL(r(0), callee_saved())), NULL));
}

static int args_length(T_expList args) {
    int len = 0;
    while (args) {
        len += 1;
        args = args->tail;
    }
    return len;
}

static Temp_tempList munchArgs_send_dfs(int ith, T_expList args) {
    if (!args) return NULL;
    Temp_tempList rest = munchArgs_send_dfs(ith + 1, args->tail);
    Temp_temp tmp1 = munchExp(args->head, NULL);
    if (ith < ARG_REGNUM) {
        emit(AS_Oper("\tmov `d0, `s0", TL(r(ith), NULL), TL(tmp1, NULL), NULL));
        return TL(r(ith), rest);
    } else {
        emit(AS_Oper("\tstr `s0, [sp, #-4]!", NULL, TL(tmp1, NULL), NULL));
        return rest;
    }
}

static Temp_tempList munchArgs_send(T_expList args) {
    if (!args) return NULL;
    return munchArgs_send_dfs(0, args);
}

static void munchArgs_recv_dfs(int ith, Temp_tempList args) {
    if (!args) return;
    if (ith < ARG_REGNUM) {
        emit(AS_Oper("\tmov `d0, `s0", TL(args->head, NULL), TL(r(ith), NULL), NULL));
    } else {
        string ir = (string) checked_malloc(IR_MAXLEN);
        sprintf(ir, "\tldr `d0, [fp, #%d]", ARCH_SIZE * (ith + 1));
        emit(AS_Oper(ir, TL(args->head, NULL), NULL, NULL));
    }
    munchArgs_recv_dfs(ith + 1, args->tail);
}

static void munchArgs_recv(Temp_tempList args) {
    if (!args) return;
    munchArgs_recv_dfs(0, args);
}