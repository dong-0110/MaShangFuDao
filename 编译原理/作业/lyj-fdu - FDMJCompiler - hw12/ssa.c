#include "ssa.h"
#include <stdio.h>

#define SSA_DEBUG
// #undef SSA_DEBUG

#define TEMP_MAXLEN 10 
#define IR_MAXLEN 200

// for topo_sort
static int nodecount, N, start;
static G_node *cfg;
static S_table benv; // table of label -> G_node
static int *mark, *sorted;
// for liveness
static S_table defori, useori; // table of (label of node n -> temps defined/used by node n)
static S_table in, out; // table of (label of node n -> temps in/out to node n)
// for find_dom
static S_table dom; // table of (label of node n -> labels of n's dominators) 
// for find_idom
static S_table idom; // table of (label of node n -> label of n's intermidiate dominator) 
static S_table idom_tree; // table of (label of node n -> label of node intermidiately dominated by n) 
// for find_df
static S_table df; // table of (label of node n -> label of n's dominator frontiers) 
// for insert_phi
static S_table defsites; // table of (temp t -> labels of node n which defines t)
static int varcount, M;
static Temp_temp *var;
static S_table defphi; // table of (label of node n -> temps defined by node n)
// for rename_var
static Temp_tempList *stack;
static Temp_tempList *repo;

static Temp_label getLabel(G_node n);
static G_node benv_look(Temp_label l);
static void benv_enter(Temp_label l, G_node n);
static Temp_tempList defori_look(Temp_label l);
static void defori_push(Temp_label l, Temp_temp d);
static Temp_tempList useori_look(Temp_label l);
static void useori_push(Temp_label l, Temp_temp d);
static Temp_tempList in_look(Temp_label l);
static void in_enter(Temp_label l, Temp_tempList ll);
static Temp_tempList out_look(Temp_label l);
static void out_enter(Temp_label l, Temp_tempList ll);
static Temp_labelList dom_look(Temp_label l);
static void dom_enter(Temp_label l, Temp_labelList ll);
static void dom_push(Temp_label l, Temp_label d);
static Temp_label idom_look(Temp_label l);
static void idom_enter(Temp_label l, Temp_label d);
static Temp_labelList idom_tree_look(Temp_label l);
static void idom_tree_push(Temp_label l, Temp_label d);
static Temp_labelList df_look(Temp_label l);
static void df_enter(Temp_label l, Temp_labelList ll);
static Temp_tempList defphi_look(Temp_label l);
static void defphi_push(Temp_label l, Temp_temp d);
static Temp_labelList defsites_look(Temp_temp l);
static void defsites_enter(Temp_temp l, Temp_labelList d);
static void defsites_push(Temp_temp l, Temp_label d);
static void stack_push(int i, Temp_temp t);
static void stack_pop(int i);
static Temp_temp stack_top(int i);
static void repo_push(int i, Temp_temp t);
static int repo_look_idx(Temp_temp t);

static void init(Temp_tempList args, G_nodeList nl);
static void topo_sort();
static void liveness();
static void find_dom();
static void find_idom();
static void find_df();
static void insert_phi();
static void rename_var();

static Temp_label getLabel(G_node n) {
    return ((AS_block)G_nodeInfo(n))->label;
}

static G_node benv_look(Temp_label l) {
	return S_look(benv, l);
}

static void benv_enter(Temp_label l, G_node n) {
	S_enter(benv, l, n);
}

static Temp_tempList defori_look(Temp_label l) {
	return S_look(defori, l);
}

static void defori_push(Temp_label l, Temp_temp d) {
    Temp_tempList tl = defori_look(l);
    if (!tl) {
        S_enter(defori, l, Temp_TempList(d, NULL));
    } else {
        for (Temp_tempList tt = tl; tt; tt = tt->tail) {
            if (tt->head == d) return;
        }
        ((binder)S_getBinder(defori, l))->value = Temp_TempList(d, tl);
    }
}

static Temp_tempList useori_look(Temp_label l) {
	return S_look(useori, l);
}

static void useori_push(Temp_label l, Temp_temp d) {
    Temp_tempList tl = useori_look(l);
    if (!tl) {
        S_enter(useori, l, Temp_TempList(d, NULL));
    } else {
        for (Temp_tempList tt = tl; tt; tt = tt->tail) {
            if (tt->head == d) return;
        }
        ((binder)S_getBinder(useori, l))->value = Temp_TempList(d, tl);
    }
}

static Temp_tempList in_look(Temp_label l) {
	return S_look(in, l);
}

static void in_enter(Temp_label l, Temp_tempList ll) {
    if (!in_look(l)) {
        S_enter(in, l, ll);
    } else {
        ((binder)S_getBinder(in, l))->value = ll;
    }
}

static Temp_tempList out_look(Temp_label l) {
	return S_look(out, l);
}

static void out_enter(Temp_label l, Temp_tempList ll) {
    if (!out_look(l)) {
        S_enter(out, l, ll);
    } else {
        ((binder)S_getBinder(out, l))->value = ll;
    }
}

static Temp_labelList dom_look(Temp_label l) {
	return S_look(dom, l);
}

static void dom_enter(Temp_label l, Temp_labelList ll) {
    if (!dom_look(l)) {
        S_enter(dom, l, ll);
    } else {
        ((binder)S_getBinder(dom, l))->value = ll;
    }
}

static void dom_push(Temp_label l, Temp_label d) {
    Temp_labelList ll = dom_look(l);
    if (!ll) {
        S_enter(dom, l, Temp_LabelList(d, NULL));
    } else {
        for (Temp_labelList tt = ll; tt; tt = tt->tail) {
            if (tt->head == d) return;
        }
        ((binder)S_getBinder(dom, l))->value = Temp_LabelList(d, ll);
    }
}

static Temp_label idom_look(Temp_label l) {
    return S_look(idom, l);
}

static void idom_enter(Temp_label l, Temp_label d) {
    if (!idom_look(l)) {
        S_enter(idom, l, d);
    } else {
        ((binder)S_getBinder(idom, l))->value = d;
    }
}

static Temp_labelList idom_tree_look(Temp_label l) {
	return S_look(idom_tree, l);
}

static void idom_tree_push(Temp_label l, Temp_label d) {
    Temp_labelList ll = idom_tree_look(l);
    if (!ll) {
        S_enter(idom_tree, l, Temp_LabelList(d, NULL));
    } else {
        for (Temp_labelList tt = ll; tt; tt = tt->tail) {
            if (tt->head == d) return;
        }
        ((binder)S_getBinder(idom_tree, l))->value = Temp_LabelList(d, ll);
    }
}

static Temp_labelList df_look(Temp_label l) {
	return S_look(df, l);
}

static void df_enter(Temp_label l, Temp_labelList ll) {
    if (!df_look(l)) {
        S_enter(df, l, ll);
    } else {
        ((binder)S_getBinder(df, l))->value = ll;
    }
}

static Temp_tempList defphi_look(Temp_label l) {
	return S_look(defphi, l);
}

static void defphi_push(Temp_label l, Temp_temp d) {
    Temp_tempList tl = defphi_look(l);
    if (!tl) {
        S_enter(defphi, l, Temp_TempList(d, NULL));
    } else {
        for (Temp_tempList tt = tl; tt; tt = tt->tail) {
            if (tt->head == d) return;
        }
        ((binder)S_getBinder(defphi, l))->value = Temp_TempList(d, tl);
    }
}

static Temp_labelList defsites_look(Temp_temp l) {
    string tmp = (string)checked_malloc(TEMP_MAXLEN);
    sprintf(tmp, "%d", l->num);
	return S_look(defsites, S_Symbol(tmp));
}

static void defsites_enter(Temp_temp l, Temp_labelList ll) {
    string tmp = (string)checked_malloc(TEMP_MAXLEN);
    sprintf(tmp, "%d", l->num);
    if (!defsites_look(l)) {
        S_enter(defsites, S_Symbol(tmp), ll);
    } else {
        ((binder)S_getBinder(defsites, S_Symbol(tmp)))->value = ll;
    }
}

static void defsites_push(Temp_temp l, Temp_label d) {
    string tmp = (string)checked_malloc(TEMP_MAXLEN);
    sprintf(tmp, "%d", l->num);
    Temp_labelList ll = defsites_look(l);
    if (!ll) {
        S_enter(defsites, S_Symbol(tmp), Temp_LabelList(d, NULL));
    } else {
        for (Temp_labelList tt = ll; tt; tt = tt->tail) {
            if (tt->head == d) return;
        }
        S_getBinder(defsites, S_Symbol(tmp))->value = Temp_LabelList(d, ll);
    }
}

static void stack_push(int i, Temp_temp t) {
    stack[i] = Temp_TempList(t, stack[i]);
}

static void stack_pop(int i) {
    stack[i] = stack[i]->tail;
}

static Temp_temp stack_top(int i) {
    return stack[i]->head;
}

static void repo_push(int i, Temp_temp t) {
    repo[i] = Temp_TempList(t, repo[i]);
}

static int repo_look_idx(Temp_temp t) {
    for (int i = 0; i < varcount; i++) {
        for (Temp_tempList tl = repo[i]; tl; tl = tl->tail) {
            if (tl->head == t) return i;
        }
    }
    return -1;
}

static void init(Temp_tempList args, G_nodeList nl) {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
#ifdef SSA_DEBUG
    fprintf(stdout, "init topo_sort\n");
    fflush(stdout);
#endif
    nodecount = N = nl->head->mygraph->nodecount;
    cfg = checked_malloc(nodecount * sizeof(G_node));
    benv = S_empty();
    mark = checked_malloc(nodecount * sizeof(int));
    sorted = checked_malloc(nodecount * sizeof(int));
    start = nl->head->mykey;
    assert(start == 0); // we insert a dummy start before SSA!
    for (G_nodeList l = nl; l; l = l->tail) {
        cfg[l->head->mykey] = l->head;
        benv_enter(getLabel(l->head), l->head);
    }
#ifdef SSA_DEBUG
    fprintf(stdout, "init liveness\n");
    fflush(stdout);
#endif
    defori = S_empty();
    useori = S_empty();
    in = S_empty();
    out = S_empty();
#ifdef SSA_DEBUG
    fprintf(stdout, "init find_dom\n");
    fflush(stdout);
#endif
    dom = S_empty();
#ifdef SSA_DEBUG
    fprintf(stdout, "init find_idom\n");
    fflush(stdout);
#endif
    idom = S_empty();
	idom_tree = S_empty();
#ifdef SSA_DEBUG
    fprintf(stdout, "init find_df\n");
    fflush(stdout);
#endif
    df = S_empty();
#ifdef SSA_DEBUG
    fprintf(stdout, "init insert_phi\n");
    fflush(stdout);
#endif
    defsites = S_empty();
    for (Temp_tempList al = args; al; al = al->tail) {
        defori_push(getLabel(cfg[start]), al->head);
        defsites_push(al->head, getLabel(cfg[start]));
    }
    for (G_nodeList l = nl; l; l = l->tail) {
        for (AS_instrList il = ((AS_block)G_nodeInfo(l->head))->instrs; il; il = il->tail) {
            AS_instr i = il->head;
            Temp_tempList tl = NULL, tt = NULL;
            if (i->kind == I_MOVE) {
                tl = i->u.MOVE.dst;
                tt = i->u.MOVE.src;
            } else if (i->kind == I_OPER) {
                tl = i->u.OPER.dst;
                tt = i->u.OPER.src;
            }
            for (; tt; tt = tt->tail) {
                if (!Temp_TempInTempList(tt->head, defori_look(getLabel(l->head))))
                    useori_push(getLabel(l->head), tt->head);
            }
            for (; tl; tl = tl->tail) {
                defori_push(getLabel(l->head), tl->head);
                defsites_push(tl->head, getLabel(l->head));
            }
        }
    }
    varcount = M = 0;
    void *top = defsites->top;
    while (top) {
        varcount += 1;
        binder b = S_getBinder(defsites, top);
        top = b->prevtop;
    }
    var = checked_malloc(varcount * sizeof(Temp_temp));
    for (Temp_tempList al = args; al; al = al->tail) {
        var[M++] = al->head;
    }
    for (G_nodeList l = nl; l; l = l->tail) {
        for (AS_instrList il = ((AS_block)G_nodeInfo(l->head))->instrs; il; il = il->tail) {
            AS_instr i = il->head;
            Temp_tempList tl = NULL;
            if (i->kind == I_MOVE) {
                tl = i->u.MOVE.dst;
            } else if (i->kind == I_OPER) {
                tl = i->u.OPER.dst;
            }
            for (; tl; tl = tl->tail) {
                bool exist = FALSE;
                for (int j = 0; j < M; j++) {
                    if (var[j] == tl->head) {
                        exist = TRUE;
                        break;
                    }
                }
                if (!exist) {
                    var[M++] = tl->head;
                }
            }
        }
    }
    defphi = S_empty();
#ifdef SSA_DEBUG
    fprintf(stdout, "init rename_var\n");
    fflush(stdout);
#endif
    stack = checked_malloc(varcount * sizeof(Temp_tempList));
    repo = checked_malloc(varcount * sizeof(Temp_tempList));
    for (int i = 0; i < varcount; i++) {
        stack[i] = NULL;
        stack_push(i, var[i]);
        repo[i] = NULL;
        repo_push(i, var[i]);
    }
#ifdef SSA_DEBUG
    fprintf(stdout, "init done\n");
    fflush(stdout);
#endif
}

static void topo_sort_dfs(int i) {
    if (mark[i]) return;
    mark[i] = TRUE;
    for (G_nodeList nl = cfg[i]->succs; nl; nl = nl->tail)
        topo_sort_dfs(nl->head->mykey);
    sorted[--N] = i;
}

static void topo_sort() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    for (int i = 0; i < nodecount; i++) {
        mark[i] = FALSE;
    }
    topo_sort_dfs(start);
}

static bool liveness_dfs(int i) {
    bool changed = FALSE;
    G_node n = cfg[i];
    // do in[n] = use[n] union (out[n] - def[n])
    Temp_tempList thisin = Temp_TempListUnion(useori_look(getLabel(n)), Temp_TempListDiff(out_look(getLabel(n)), defori_look(getLabel(n))));
    // do out[n] = union_s in succ[n] (in[s])
    Temp_tempList thisout = NULL;
    for (G_nodeList s = n->succs; s; s = s->tail) {
        thisout = Temp_TempListUnion(thisout, in_look(getLabel(s->head)));
    }
    // See if any in/out changed
    if (!(Temp_TempListEq(in_look(getLabel(n)), thisin) && Temp_TempListEq(out_look(getLabel(n)), thisout)))
        changed = TRUE;
    // enter the new info
    in_enter(getLabel(n), thisin);
    out_enter(getLabel(n), thisout);
    return changed;
}

static void liveness() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    bool changed = TRUE;
    int iter = 0;
    while (changed) {
        iter += 1;
        changed = FALSE;
        for (int i = nodecount - 1; i >= 0; i--) {
            int n = sorted[i];
            if (liveness_dfs(n)) {
                changed = TRUE;
            }
        }
    }
#ifdef SSA_DEBUG
    fprintf(stdout, "iter: %d\n", iter);
    fflush(stdout);
#endif
}

static void find_dom() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    // init
    Temp_labelList all = NULL;
    for (int i = 0; i < nodecount; i++) {
        all = Temp_LabelList(getLabel(cfg[i]), all);
    }
    for (int i = 0; i < nodecount; i++) {
        int n = sorted[i];
        if (n == start) { // dom[s0] = {s0}
            dom_push(getLabel(cfg[n]), getLabel(cfg[n]));
        } else { // dom[n] = all
            dom_enter(getLabel(cfg[n]), all);
        }
    }
    // dom[n] = {n} union (intersect_p in preds[n] (dom[p]))
    bool changed = TRUE;
    while (changed) {
        changed = FALSE;
        for (int i = 0; i < nodecount; i++) {
            int n = sorted[i];
            if (n == start) continue;
            G_node node = cfg[n];
            Temp_labelList inter = NULL;
            for (G_nodeList l = node->preds; l; l = l->tail) {
                if (!inter) {
                    inter = dom_look(getLabel(l->head));
                } else {
                    inter = Temp_LabelListInter(inter, dom_look(getLabel(l->head)));
                }
            }
            Temp_labelList uni = Temp_LabelListUnion(Temp_LabelList(getLabel(node), NULL), inter);
            if (!Temp_LabelListEq(dom_look(getLabel(node)), uni)) {
                changed = TRUE;
            }
            dom_enter(getLabel(node), uni);
        }
    }
}

static void find_idom() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    for (int i = 0; i < nodecount; i++) {
        int n = sorted[i];
        if (n == start) continue;
        for (Temp_labelList ll = dom_look(getLabel(cfg[n])); ll; ll = ll->tail) {
            if (ll->head == getLabel(cfg[n])) continue;
            bool is = TRUE, checked = FALSE;
            for (Temp_labelList dd = dom_look(getLabel(cfg[n])); dd; dd = dd->tail) {
                if (dd->head == getLabel(cfg[n]) || ll->head == dd->head) continue;
                checked = TRUE;
                if (Temp_LabelInLabelList(ll->head, dom_look(dd->head))) {
                    is = FALSE;
                    break;
                }
            }
            if (is || !checked) {
                idom_enter(getLabel(cfg[n]), ll->head);
                idom_tree_push(ll->head, getLabel(cfg[n]));
            }
        }
    }
}

static void find_df_dfs(int n) {
    Temp_labelList S = NULL;
    for (G_nodeList nl = cfg[n]->succs; nl; nl = nl->tail) {
        G_node y = nl->head;
        if (idom_look(getLabel(y)) != getLabel(cfg[n])) {
            S = Temp_LabelListUnion(S, Temp_LabelList(getLabel(y), NULL));
        }
    }
    for (Temp_labelList ll = idom_tree_look(getLabel(cfg[n])); ll; ll = ll->tail) {
        G_node c = benv_look(ll->head);
        find_df_dfs(c->mykey);
        for (Temp_labelList dd = df_look(getLabel(c)); dd; dd = dd->tail) {
            G_node w = benv_look(dd->head);
            if (!(Temp_LabelInLabelList(getLabel(cfg[n]), dom_look(getLabel(w)))) || cfg[n] == w) {
                S = Temp_LabelListUnion(S, Temp_LabelList(getLabel(w), NULL));
            }
        }
    }
    df_enter(getLabel(cfg[n]), S);
}

static void find_df() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    find_df_dfs(start);
}

static void insert_phi() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    for (int i = 0; i < varcount; i++) {
        Temp_temp a = var[i];
#ifdef SSA_DEBUG
    fprintf(stdout, "considering t%d\n", a->num);
    fflush(stdout);
#endif
        Temp_labelList W = defsites_look(a);
        while (W) {
            G_node n = benv_look(W->head);
            W = W->tail;
            for (Temp_labelList tl = df_look(getLabel(n)); tl; tl = tl->tail) {
                G_node Y = benv_look(tl->head);
                if (!Temp_TempInTempList(a, defphi_look(getLabel(Y)))) {
                    if (!Temp_TempInTempList(a, in_look(getLabel(Y)))) continue;
                    AS_instrList il = ((AS_block)G_nodeInfo(Y))->instrs;
#ifdef SSA_DEBUG
    fprintf(stdout, "insert phi for t%d from [%s] to [%s]\n", a->num, Temp_labelstring(getLabel(n)), Temp_labelstring(getLabel(Y)));
    fflush(stdout);
#endif
                    string ir = (char*) checked_malloc(IR_MAXLEN);
                    sprintf(ir, "%%`d0 = phi i64 ");
                    Temp_tempList phi = NULL;
                    int j = 0;
                    for (G_nodeList nl = Y->preds; nl; nl = nl->tail, j += 1) {
                        if (j != 0) sprintf(ir, "%s, ", ir);
                        sprintf(ir, "%s[%%`s%d, %%%s]", ir, j, Temp_labelstring(getLabel(nl->head)));
                        phi = Temp_TempList(a, phi);
                    }
                    il->tail = AS_InstrList(AS_Oper(ir, Temp_TempList(a, NULL), phi, NULL), il->tail);
                    defphi_push(getLabel(Y), a);
                    if (!Temp_TempInTempList(a, defori_look(getLabel(Y)))) {
                        W = Temp_LabelListUnion(W, Temp_LabelList(getLabel(Y), NULL));
                    }
                }
            }
        }
    }
}

static void rename_var_dfs(G_node n) {
#ifdef SSA_DEBUG
    fprintf(stdout, "%s(%s)\n", __func__, Temp_labelstring(((AS_block)G_nodeInfo(n))->label));
    fflush(stdout);
#endif
    for (AS_instrList il = ((AS_block)G_nodeInfo(n))->instrs; il; il = il->tail) {
        AS_instr S = il->head;
        if (S->kind == I_MOVE || S->kind == I_OPER) {
            bool isPhi = FALSE;
            if (S->kind == I_OPER) {
                for (int j = 0; j < strlen(S->u.OPER.assem); j++) {
                    if (S->u.OPER.assem[j] == '[') {
                        isPhi = TRUE;
                        break;
                    }
                }
            }
            if (!isPhi) {
                Temp_tempList tl = NULL;
                if (S->kind == I_MOVE) {
                    tl = S->u.MOVE.src;
                } else if (S->kind == I_OPER) {
                    tl = S->u.OPER.src;
                }
                for (; tl; tl = tl->tail) {
                    int idx = repo_look_idx(tl->head);
                    assert(idx != -1);
#ifdef SSA_DEBUG
    fprintf(stdout, "[%s][use]replace t%d with t%d\n", Temp_labelstring(getLabel(n)), tl->head->num, stack_top(idx)->num);
#endif
                    tl->head = stack_top(idx);
                }
            } 
        }
        Temp_tempList tl = NULL;
        if (S->kind == I_MOVE) {
            tl = S->u.MOVE.dst;
        } else if (S->kind == I_OPER) {
            tl = S->u.OPER.dst;
        }
        for (; tl; tl = tl->tail) {
            int idx = repo_look_idx(tl->head);
            assert(idx != -1);
            Temp_temp tmp = Temp_newtemp();
            stack_push(idx, tmp);
            repo_push(idx, tmp);
#ifdef SSA_DEBUG
    fprintf(stdout, "[%s][def]replace t%d with t%d\n", Temp_labelstring(getLabel(n)), tl->head->num, stack_top(idx)->num);
#endif
            tl->head = stack_top(idx);
        }
    }
    for (G_nodeList nl = n->succs; nl; nl = nl->tail) {
        G_node Y = nl->head;
        int j = 0;
        for (G_nodeList dd = Y->preds; dd; dd = dd->tail) {
            if (n == dd->head) break;
            j += 1;
        }
        for (AS_instrList il = ((AS_block)G_nodeInfo(Y))->instrs; il; il = il->tail) {
            AS_instr S = il->head;
            if (S->kind == I_OPER) {
                bool isPhi = FALSE;
                if (S->kind == I_OPER) {
                    for (int j = 0; j < strlen(S->u.OPER.assem); j++) {
                        if (S->u.OPER.assem[j] == '[') {
                            isPhi = TRUE;
                            break;
                        }
                    }
                }
                if (isPhi) {
                    Temp_tempList tl = S->u.OPER.src;
                    for (int k = 0; k < j; k++) {
                        tl = tl->tail;
                    }
                    int idx = repo_look_idx(tl->head);
                    assert(idx != -1);
#ifdef SSA_DEBUG
    fprintf(stdout, "[%s][use]replace t%d with t%d\n", Temp_labelstring(getLabel(Y)), tl->head->num, stack_top(idx)->num);
#endif
                    tl->head = stack_top(idx);
                } 
            }
        }
    }
    for (Temp_labelList ll = idom_tree_look(getLabel(n)); ll; ll = ll->tail) {
        rename_var_dfs(benv_look(ll->head));
    }
    for (AS_instrList il = ((AS_block)G_nodeInfo(n))->instrs; il; il = il->tail) {
        AS_instr S = il->head;
        Temp_tempList tl = NULL;
        if (S->kind == I_MOVE) {
            tl = S->u.MOVE.dst;
        } else if (S->kind == I_OPER) {
            tl = S->u.OPER.dst;
        }
        for (; tl; tl = tl->tail) {
            int idx = repo_look_idx(tl->head);
            assert(idx != -1);
            stack_pop(idx);
        }
    }
}

static void rename_var() {
#ifdef SSA_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    rename_var_dfs(cfg[start]);
}

AS_blockList ssa(Temp_tempList args, G_nodeList nl) {
    if (!nl) return NULL;
#ifdef SSA_DEBUG
    fprintf(stdout, "------Original LLVM IR------\n");
    for (G_nodeList dd = nl; dd; dd = dd->tail) {
        AS_printInstrList(stdout, ((AS_block)G_nodeInfo(dd->head))->instrs, Temp_name());
    }
    fprintf(stdout, "\n\n");
    fprintf(stdout, "------Basic Block Graph------\n");
    Show_bg(stdout, nl);
    fprintf(stdout, "\n\n");
#endif
    init(args, nl);
#ifdef SSA_DEBUG
    fprintf(stdout, "nodecount=%d, varcount=%d, s0=%d(%s)\n", nodecount, varcount, start, Temp_labelstring(getLabel(cfg[start])));
    fprintf(stdout, "defsites:\n");
    for (int i = 0; i < varcount; i++) {
        fprintf(stdout, "t%d: ", var[i]->num);
        for (Temp_labelList ll = defsites_look(var[i]); ll; ll = ll->tail) {
            fprintf(stdout, "%s ", Temp_labelstring(ll->head));
        }
        fprintf(stdout, "\n");
    }
    fprintf(stdout, "\n\n");
#endif
    topo_sort(nl);
#ifdef SSA_DEBUG
    for (int i = 0; i < nodecount; i++) {
        fprintf(stdout, "%s ", Temp_labelstring(getLabel(cfg[sorted[i]])));
    }
    fprintf(stdout, "\n\n");
#endif
    liveness();
#ifdef SSA_DEBUG
    for (int i = 0; i < nodecount; i++) {
        fprintf(stdout, "%s: \n", Temp_labelstring(getLabel(cfg[i])));
        fprintf(stdout, "def: ");
        for (Temp_tempList ll = defori_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "t%d ", ll->head->num);
        }
        fprintf(stdout, "\n");
        fprintf(stdout, "use: ");
        for (Temp_tempList ll = useori_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "t%d ", ll->head->num);
        }
        fprintf(stdout, "\n");
        fprintf(stdout, "in: ");
        for (Temp_tempList ll = in_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "t%d ", ll->head->num);
        }
        fprintf(stdout, "\n");
        fprintf(stdout, "out: ");
        for (Temp_tempList ll = out_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "t%d ", ll->head->num);
        }
        fprintf(stdout, "\n");
    }
    fprintf(stdout, "\n\n");
#endif
    find_dom();
#ifdef SSA_DEBUG
    for (int i = 0; i < nodecount; i++) {
        fprintf(stdout, "%s: ", Temp_labelstring(getLabel(cfg[i])));
        for (Temp_labelList ll = dom_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "%s ", Temp_labelstring(ll->head));
        }
        fprintf(stdout, "\n");
    }
    fprintf(stdout, "\n\n");
#endif
    find_idom();
#ifdef SSA_DEBUG
    fprintf(stdout, "idom:\n");
    for (int i = 0; i < nodecount; i++) {
        fprintf(stdout, "%s: ", Temp_labelstring(getLabel(cfg[i])));
        Temp_label l = idom_look(getLabel(cfg[i]));
        if (l) {
            fprintf(stdout, "%s ", Temp_labelstring(l));
        }
        fprintf(stdout, "\n");
    }
    fprintf(stdout, "idom_tree:\n");
    for (int i = 0; i < nodecount; i++) {
        fprintf(stdout, "%s: ", Temp_labelstring(getLabel(cfg[i])));
        for (Temp_labelList ll = idom_tree_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "%s ", Temp_labelstring(ll->head));
        }
        fprintf(stdout, "\n");
    }
    fprintf(stdout, "\n\n");
#endif
    find_df();
#ifdef SSA_DEBUG
    for (int i = 0; i < nodecount; i++) {
        fprintf(stdout, "%s: ", Temp_labelstring(getLabel(cfg[i])));
        for (Temp_labelList ll = df_look(getLabel(cfg[i])); ll; ll = ll->tail) {
            fprintf(stdout, "%s ", Temp_labelstring(ll->head));
        }
        fprintf(stdout, "\n");
    }
    fprintf(stdout, "\n\n");
#endif
    insert_phi();
#ifdef SSA_DEBUG
    fprintf(stdout, "\n\n");
    fprintf(stdout, "------LLVM IR with phi------\n");
    for (G_nodeList dd = nl; dd; dd = dd->tail) {
        AS_printInstrList(stdout, ((AS_block)G_nodeInfo(dd->head))->instrs, Temp_name());
    }
    fprintf(stdout, "\n\n");
#endif
    rename_var();
#ifdef SSA_DEBUG
    fprintf(stdout, "\n\n");
    fprintf(stdout, "------Final LLVM IR------\n");
    for (G_nodeList dd = nl; dd; dd = dd->tail) {
        AS_printInstrList(stdout, ((AS_block)G_nodeInfo(dd->head))->instrs, Temp_name());
    }
    fprintf(stdout, "\n\n");
#endif
    AS_blockList ans = NULL;
    for (G_nodeList dd = nl; dd; dd = dd->tail) {
        ans = AS_BlockSplice(ans, AS_BlockList((AS_block)G_nodeInfo(dd->head), NULL));
    }
    return ans;
}
