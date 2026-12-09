#include "frame.h"

Temp_temp r(int i) {
	assert(0 <= i && i <= 10);
    return Temp_namedtemp(i);
}

Temp_temp lr() {
    return Temp_namedtemp(14);
}

Temp_temp ip() {
    return Temp_namedtemp(12);
}

Temp_tempList caller_saved() {
    Temp_tempList ans = Temp_TempList(ip(), Temp_TempList(lr(), NULL));
    for (int i = 3; i >= 0; i--) {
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
