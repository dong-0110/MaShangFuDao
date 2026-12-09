#ifndef FRAME_H
#define FRAME_H

#include "temp.h"
#include "util.h"

Temp_temp r(int i);
Temp_temp lr();

Temp_tempList caller_saved();
Temp_tempList callee_saved();

#endif