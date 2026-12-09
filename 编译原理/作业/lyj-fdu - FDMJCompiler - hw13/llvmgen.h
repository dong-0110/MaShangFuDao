#ifndef LLVMGEN_H
#define LLVMGEN_H

#include "assem.h"
#include "config.h"
#include "treep.h"
#include "util.h"

AS_instrList llvmbody(T_stmList stmList);
AS_instrList llvmbodybeg(Temp_label lbeg);
AS_instrList llvmprolog(string methodname, Temp_tempList args);
AS_instrList llvmepilog(Temp_label lend);

#endif
