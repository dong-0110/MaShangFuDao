#ifndef ARMGEN_H
#define ARMGEN_H

#include "assem.h"
#include "config.h"
#include "frame.h"
#include "treep.h"
#include "util.h"

AS_instrList armprolog(string methodname, Temp_tempList args);
AS_instrList armbody(T_stmList stmList);
AS_instrList armepilog(Temp_label lend);

#endif
