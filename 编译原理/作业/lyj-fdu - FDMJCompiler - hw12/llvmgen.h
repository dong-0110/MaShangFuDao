#ifndef LLVMGEN_H
#define LLVMGEN_H

#include "util.h"
#include "assem.h"
#include "treep.h"

AS_instrList llvmbody(T_stmList stmList);
AS_instrList llvmbodybeg(Temp_label lbeg);
AS_instrList llvmprolog(string methodname, Temp_tempList args);
AS_instrList llvmepilog(Temp_label lend);

#endif
