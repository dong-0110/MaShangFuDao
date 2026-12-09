#include <stdio.h>
#include "util.h"
#include "fdmjast.h"
#include "prog1.h"
#include "semant.h"

int main(int argc, const char * argv[]) {
    A_prog root = prog1();
	assert(root);
    transA_Prog(stdout, root);
	return 0;
}
