#ifndef ENV_H
#define ENV_H

#include "types.h"
#include "symbol.h"

typedef struct E_enventry_ *E_enventry;

struct E_enventry_ {
	enum {E_varEntry} kind;
	union {
		struct {
			Ty_ty value;
			Ty_ty location;
		} var;
	} u;
};

E_enventry E_VarEntry(Ty_ty value, Ty_ty location);

#endif
