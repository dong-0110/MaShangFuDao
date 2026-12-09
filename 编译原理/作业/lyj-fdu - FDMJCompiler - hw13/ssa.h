#ifndef SSA_H
#define SSA_H

#include "assem.h"
#include "assemblock.h"
#include "bg.h"
#include "config.h"
#include "graph.h"
#include "liveness.h"
#include "symbol.h"
#include "util.h"

AS_blockList ssa(Temp_tempList args, G_nodeList nl);

#endif