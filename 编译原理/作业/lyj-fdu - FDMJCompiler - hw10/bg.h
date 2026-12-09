#ifndef BG_H
#define BG_H

#include <stdio.h>
#include <stdlib.h>
#include "util.h"
#include "assemblock.h"
#include "table.h"
#include "graph.h"
#include "symbol.h"
#include "temp.h"
#include "assem.h"

/* Block graph */

G_nodeList Create_bg(AS_blockList); /* create bg from blocklist */
void Show_bg(FILE *, G_nodeList);
G_graph Bg_graph(); /* get the block graph */

#endif

