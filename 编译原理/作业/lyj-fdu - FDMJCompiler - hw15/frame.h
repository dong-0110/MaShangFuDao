#ifndef FRAME_H
#define FRAME_H

#include "temp.h"
#include "util.h"

/* convention
1. we can only use 13 registers below: r0-r10, ip(r12), lr(r14), among them:
    r0-r3 are used to pass first 4 args in armgen
    r0-r9 are used to simplify in regalloc
    r10, ip, lr are used to spill in regalloc
2. fp(r11), sp(r13), pc(r15) are hidden
3. r4-r10, fp, lr should be saved at the start of function
    r4-r10, fp are needed to be restored
    lr is not needed to be restroed
4. r0-r3, ip, lr should be saved before calling function
*/

#define ARG_REGNUM 4 // r0-r3
#define SIMPLIFY_REGNUM 10 // r0-r9
#define SPILL_REGNUM 3 // r10, ip, lr
#define SAVED_REGNUM 9 // callee_saved: r4-r10, fp, lr

Temp_temp r(int i); // r0-r10
Temp_temp ip(); // r12
Temp_temp lr(); // r14

Temp_tempList caller_saved(); // r0-r3, ip, lr

#endif