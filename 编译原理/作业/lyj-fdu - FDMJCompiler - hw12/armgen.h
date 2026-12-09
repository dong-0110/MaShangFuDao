#ifndef ARMGEN_H
#define ARMGEN_H

#include "util.h"
#include "assem.h"
#include "frame.h"
#include "treep.h"

AS_instrList armprolog(string methodname, Temp_tempList args);
AS_instrList armbody(T_stmList stmList);
AS_instrList armepilog(Temp_label lend);

#endif
