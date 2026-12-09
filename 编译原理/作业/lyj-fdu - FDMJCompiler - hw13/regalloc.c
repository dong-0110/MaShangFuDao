#include "regalloc.h"

#define LIVENESS_DEBUG
#undef  LIVENESS_DEBUG

#define REGALLOC_DEBUG
// #undef  REGALLOC_DEBUG

typedef struct vertex_ *vertex;
struct vertex_ {
    Temp_temp t;
    bool inGraph;
};
static vertex Vertex(Temp_temp t);
static int node_degree(G_node n);

static G_nodeList ig; // interference graph
static G_graph cg; // color graph
static Temp_tempList simplify_stack, spill_stack;
static int offset;
static TAB_table spill_offset; // my temp -> offset
static TAB_table temp_color; // my temp -> sys temp
static Temp_temp simplify_reg[SIMPLIFY_REGNUM]; // r0-r8 to simplify
static Temp_temp spill_reg[SPILL_REGNUM]; // r9,r10,r14 to spill
bool spill_occupied[SPILL_REGNUM];

static G_node cg_look(Temp_temp t);
static void cg_addNode(Temp_temp t);
static void cg_addEdge(Temp_temp t1, Temp_temp t2);
static void simplify_push(Temp_temp t);
static Temp_temp simplify_pop();
static void simplify_dump();
static void spill_push(Temp_temp t);
static Temp_temp spill_pop();
static void spill_dump();
static int get_real_offset(int off);
static int spill_offset_look(Temp_temp t);
static void spill_offset_enter(Temp_temp t);
static Temp_temp temp_color_look(Temp_temp t);
static void temp_color_enter(Temp_temp t, Temp_temp c);
static void temp_color_dump();
static Temp_temp alloc_spill_reg(Temp_temp t);
static void free_spill_reg(Temp_temp t);

static void build(AS_instrList il);
static void simplify();
static vertex potential_spill();
static void color();
static void adjust(AS_instrList il);

static vertex Vertex(Temp_temp t) {
    vertex n = checked_malloc(sizeof(*n));
    n->t = t;
    n->inGraph = TRUE;
    return n;
}

static int node_degree(G_node n) {
    int degree = 0;
    for (G_nodeList nl = G_adj(n); nl; nl = nl->tail) {
        if (((vertex)G_nodeInfo(nl->head))->inGraph) {
            degree += 1;
        }
    }
    return degree;
}

static G_node cg_look(Temp_temp t) {
	for (G_nodeList nl = G_nodes(cg); nl != NULL; nl = nl->tail) {
		if (((vertex)G_nodeInfo(nl->head))->t == t) {
			return nl->head;
		}
	}
	return G_Node(cg, Vertex(t));
}

static void cg_addNode(Temp_temp t) {
	cg_look(t);
}

static void cg_addEdge(Temp_temp t1, Temp_temp t2) {
	G_addEdge(cg_look(t1), cg_look(t2));
}

static void simplify_push(Temp_temp t) {
    simplify_stack = Temp_TempList(t, simplify_stack);
}

static Temp_temp simplify_pop() {
    assert(simplify_stack);
    Temp_temp ans = simplify_stack->head;
    simplify_stack = simplify_stack->tail;
    return ans;
}

static void simplify_dump() {
    fprintf(stdout, "simplify_stack: ");
    for (Temp_tempList tl = simplify_stack; tl; tl = tl->tail) {
        fprintf(stdout, "%d ", tl->head->num);
    }
    fprintf(stdout, "\n");
}

static void spill_push(Temp_temp t) {
    spill_stack = Temp_TempList(t, spill_stack);
}

static Temp_temp spill_pop() {
    assert(spill_stack);
    Temp_temp ans = spill_stack->head;
    spill_stack = spill_stack->tail;
    return ans;
}

static void spill_dump() {
    fprintf(stdout, "spill_stack: ");
    for (Temp_tempList tl = spill_stack; tl; tl = tl->tail) {
        fprintf(stdout, "%d ", tl->head->num);
    }
    fprintf(stdout, "\n");
}

static int get_real_offset(int off) {
    return ARCH_SIZE * (off + SAVED_REGNUM - 1);
}

static int spill_offset_look(Temp_temp t) {
    int *off = (int*)TAB_look(spill_offset, t);
    assert(off);
    return *off;
}

static void spill_offset_enter(Temp_temp t) {
    assert(!TAB_look(spill_offset, t));
    int *off = checked_malloc(sizeof(*off));
    *off = get_real_offset(++offset);
    TAB_enter(spill_offset, t, off);
}

static Temp_temp temp_color_look(Temp_temp t) {
    return (Temp_temp)TAB_look(temp_color, t);
}

static void temp_color_enter(Temp_temp t, Temp_temp c) {
    if (!TAB_getBinder(temp_color, t)) {
        TAB_enter(temp_color, t, c);
    } else {
        TAB_getBinder(temp_color, t)->value = c;
    }
}

static void temp_color_dump() {
    for (G_nodeList nl = G_nodes(cg); nl; nl = nl->tail) {
        Temp_temp tmp = ((vertex)G_nodeInfo(nl->head))->t;
        fprintf(stdout, "%d: ", tmp->num);
        Temp_temp c = temp_color_look(tmp);
        if (c) {
            fprintf(stdout, "%d", c->num);
        }
        fprintf(stdout, "\n");
    }
}

static Temp_temp alloc_spill_reg(Temp_temp t) {
    Temp_temp c = NULL;
    for (int i = 0; i < SPILL_REGNUM; i++) {
        if (spill_occupied[i]) continue;
        spill_occupied[i] = TRUE;
        c = spill_reg[i];
        break;
    }
    assert(c);
    temp_color_enter(t, c);
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "spill r%d -> r%d\n", t->num, c->num);
    fflush(stdout);
#endif
    return c;
}

static void free_spill_reg(Temp_temp t) {
    Temp_temp c = temp_color_look(t);
    int idx = -1;
    for (int i = 0; i < SPILL_REGNUM; i++) {
        if (spill_reg[i] == c) {
            idx = i;
            break;
        }
    }
    assert(idx != -1);
    temp_color_enter(t, NULL);
    spill_occupied[idx] = FALSE;
}

static void build(AS_instrList il) {
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    // control flow analysis
    G_graph fg = FG_AssemFlowGraph(il);
#ifdef LIVENESS_DEBUG
    fprintf(stdout, "------Flow Graph------\n");
    G_show(stdout, G_nodes(fg), (void*)FG_show);
    fflush(stdout);
#endif
    // data flow analysis
    G_nodeList lg = Liveness(G_nodes(fg));
#ifdef LIVENESS_DEBUG
    fprintf(stdout, "------Liveness Graph------\n");
    Show_Liveness(stdout, lg);
    fflush(stdout);
#endif
    ig = Create_ig(lg);
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------Interference Graph------\n");
    Show_ig(stdout, ig);
    fflush(stdout);
#endif
    cg = G_Graph();
    simplify_stack = NULL;
    spill_stack = NULL;
    offset = 0;
    spill_offset = TAB_empty();
    temp_color = TAB_empty();
    for (int i = 0; i < SIMPLIFY_REGNUM; i++) {
        simplify_reg[i] = r(i);
        temp_color_enter(simplify_reg[i], simplify_reg[i]);
    }
    spill_reg[0] = r(10);
    spill_reg[1] = ip();
    spill_reg[2] = lr();
    for (int i = 0; i < SPILL_REGNUM; i++) {
        temp_color_enter(spill_reg[i], spill_reg[i]); // pre-color
        spill_occupied[i] = FALSE;
    }
    for (G_nodeList nl = ig; nl; nl = nl->tail) {
        cg_addNode((Temp_temp)G_nodeInfo(nl->head));
        for (G_nodeList succ = G_succ(nl->head); succ; succ = succ->tail) {
            cg_addEdge((Temp_temp)G_nodeInfo(nl->head), (Temp_temp)G_nodeInfo(succ->head));
        }
    }
}

static bool can_simplify(G_node n) {
    vertex v = (vertex)G_nodeInfo(n);
    if (temp_color_look(v->t) // has been colored
        || !v->inGraph // has been simplified of spilled
    ) return FALSE;
    return node_degree(n) < SIMPLIFY_REGNUM;
}

static void simplify() {
    bool find = TRUE;
    while (find) {
        find = FALSE;
        for (G_nodeList nl = G_nodes(cg); nl; nl = nl->tail) {
            if (!can_simplify(nl->head)) continue;
            vertex v = (vertex)G_nodeInfo(nl->head);
            v->inGraph = FALSE;
            simplify_push(v->t);
            find = TRUE;
            break;
        }
    }
}

static bool can_spill(G_node n) {
    vertex v = (vertex)G_nodeInfo(n);
    if (temp_color_look(v->t) // has been colored
        || !v->inGraph // has been simplified of spilled
    ) return FALSE;
    return node_degree(n) >= SIMPLIFY_REGNUM;
}

static vertex potential_spill() {
    vertex v = NULL;
    for (G_nodeList nl = G_nodes(cg); nl; nl = nl->tail) {
        if (!can_spill(nl->head)) continue;
        v = (vertex)G_nodeInfo(nl->head);
        v->inGraph = FALSE;
        spill_push(v->t);
        break;
    }
    return v;
}

static Temp_temp select_simplify_color(G_node n) {
    bool simplify_occupied[SIMPLIFY_REGNUM] = {FALSE};
    for (G_nodeList nl = G_adj(n); nl; nl = nl->tail) {
        vertex v = (vertex)G_nodeInfo(nl->head);
        if (!v->inGraph) continue;
        Temp_temp c = temp_color_look(v->t);
        for (int i = 0; i < SIMPLIFY_REGNUM; i++) {
            if (simplify_reg[i] != c) continue;
            simplify_occupied[i] = TRUE;
            break;
        }
    }
    for (int i = 0; i < SIMPLIFY_REGNUM; i++) {
        if (simplify_occupied[i]) continue;
#ifdef REGALLOC_DEBUG
        fprintf(stdout, "color r%d -> r%d\n", ((vertex)G_nodeInfo(n))->t->num, simplify_reg[i]->num);
#endif
        return simplify_reg[i];
    }
    return NULL;
}

static void color() {
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    // simplify
    while (simplify_stack) {
        Temp_temp t = simplify_pop();
        G_node n = cg_look(t);
        Temp_temp c = select_simplify_color(n);
        assert(c);
        vertex v = (vertex)G_nodeInfo(n);
        v->inGraph = TRUE;
        temp_color_enter(t, c);
    }
    // fake spill
    vertex v = NULL;
    bool fakespill = TRUE;
    while (fakespill) {
        fakespill = FALSE;
        if (!spill_stack) break;
        Temp_temp t = spill_stack->head;
        G_node n = cg_look(t);
        Temp_temp c = select_simplify_color(n);
        if (c) {
            v = (vertex)G_nodeInfo(n);
            v->inGraph = TRUE;
            temp_color_enter(t, c);
            fakespill = TRUE;
            spill_stack = spill_stack->tail;
            continue;
        }
        Temp_tempList last = spill_stack;
        Temp_tempList cur = spill_stack->tail;
        while (cur) {
            t = cur->head;
            n = cg_look(t);
            c = select_simplify_color(n);
            if (c) {
                v = (vertex)G_nodeInfo(n);
                v->inGraph = TRUE;
                temp_color_enter(t, c);
                fakespill = TRUE;
                last->tail = cur->tail;
                break;
            }
            last = cur;
            cur = cur->tail;
        }
    }
    // actual spill
    for (Temp_tempList tl = spill_stack; tl; tl = tl->tail) {
        spill_offset_enter(tl->head);
    }
}

static Temp_tempList getSrc(AS_instr i) {
    switch (i->kind) {
    case I_OPER:
        return i->u.OPER.src;
    case I_MOVE:
        return i->u.MOVE.src;
    default:
        return NULL;
    }
}

static Temp_tempList getDst(AS_instr i) {
    switch (i->kind) {
    case I_OPER:
        return i->u.OPER.dst;
    case I_MOVE:
        return i->u.MOVE.dst;
    default:
        return NULL;
    }
}

static bool isSpillReg(Temp_temp t) {
    for (int i = 0; i < SPILL_REGNUM; i++) {
        if (spill_reg[i] == t) return TRUE;
    }
    return FALSE;
}

static void adjust(AS_instrList il) {
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------%s------\n", __func__);
    fflush(stdout);
#endif
    AS_instrList last = NULL;
    AS_instrList cur = il;
    if (offset > 0) {
        while (cur) {
            if (cur->head->kind == I_LABEL) {
                string ir = (string) checked_malloc(IR_MAXLEN);
                sprintf(ir, "\tsub sp, fp, #%d", get_real_offset(offset));
                last = last->tail = AS_InstrList(AS_Oper(ir, NULL, NULL, NULL), cur);
                break;
            }
            last = cur;
            cur = cur->tail;
        }
        last = NULL;
        cur = il;
    }
    Temp_tempList src = NULL;
    Temp_tempList dst = NULL;
    Temp_tempList spm = NULL;
    while (cur) {
        spm = NULL;
        src = getSrc(cur->head);
        for (Temp_tempList tl = src; tl; tl = tl->tail) {
            Temp_temp c = temp_color_look(tl->head);
            if (!c) c = alloc_spill_reg(tl->head);
            if (isSpillReg(c) && !isSpillReg(tl->head)) {
                string ir = (string) checked_malloc(IR_MAXLEN);
                sprintf(ir, "\tldr `d0, [fp, #-%d]", spill_offset_look(tl->head));
                last = last->tail = AS_InstrList(AS_Oper(ir, Temp_TempList(c, NULL), NULL, NULL), cur);
                spm = Temp_TempList(tl->head, spm);
            }
            tl->head = c;
        }
        dst = getDst(cur->head);
        for (Temp_tempList tl = dst; tl; tl = tl->tail) {
            Temp_temp c = temp_color_look(tl->head);
            if (!c) c = alloc_spill_reg(tl->head);
            if (isSpillReg(c) && !isSpillReg(tl->head)) {
                string ir = (string) checked_malloc(IR_MAXLEN);
                sprintf(ir, "\tstr `s0, [fp, #-%d]", spill_offset_look(tl->head));
                cur->tail = AS_InstrList(AS_Oper(ir, NULL, Temp_TempList(c, NULL), NULL), cur->tail);
                spm = Temp_TempList(tl->head, spm);
            }
            tl->head = c;
        }
        for (Temp_tempList tl = spm; tl; tl = tl->tail) {
            free_spill_reg(tl->head);
        }
        if (cur->head->kind == I_MOVE && src->head == dst->head) {
            last->tail = cur->tail;
            cur = last;
        }
        last = cur;
        cur = cur->tail;
    }
}

AS_instrList regalloc(AS_instrList il) {
    if (!il) return NULL;
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------Original ARM assem------\n");
    AS_printInstrList(stdout, il, Temp_name());
    fprintf(stdout, "\n\n");
    fflush(stdout);
#endif
    build(il);
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------Original color map------\n");
    temp_color_dump();
    fprintf(stdout, "\n\n");
    fflush(stdout);
#endif
    do {
        simplify();
    } while (potential_spill());
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------simplify and potential_spill------\n");
    simplify_dump();
    spill_dump();
    fprintf(stdout, "\n\n");
    fflush(stdout);
#endif
    color();
#ifdef REGALLOC_DEBUG
    fprintf(stdout, "------Final color map------\n");
    temp_color_dump();
    fprintf(stdout, "\n\n");
    fflush(stdout);
#endif
    adjust(il);
    return il;
}
