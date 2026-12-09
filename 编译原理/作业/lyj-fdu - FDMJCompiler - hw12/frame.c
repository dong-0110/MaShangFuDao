#include "frame.h"

static const int IR_MAXLEN = 200;

Temp_temp r(int i) {
	assert(0 <= i && i <= 10);
    return Temp_namedtemp(i);
}

Temp_temp lr() {
    return Temp_namedtemp(14);
}

Temp_tempList caller_saved() {
    Temp_tempList ans = Temp_TempList(r(3), NULL);
    for (int i = 2; i >= 0; i--) {
        ans = Temp_TempList(r(i), ans);
    }
    return ans;
}

Temp_tempList callee_saved() {
    Temp_tempList ans = Temp_TempList(r(10), NULL);
    for (int i = 9; i >= 4; i--) {
        ans = Temp_TempList(r(i), ans);
    }
    return ans;
}
