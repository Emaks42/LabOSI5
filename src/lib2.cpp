#include "lib.h"

extern "C" {
int GCF(int a, int b) {
    if (a < b) {
        std::swap(a, b);
    }
    int r = a % b;
    while (r != 0) {
        a = b;
        b = r;
        r = a % b;
    }
    return b;
}

float Pi(int k) {
    float res = 0;
    for (int i = 0; i < k; ++i) {
        res += (i & 1 ? -1 : 1) * (1.0 / ((i + 1) * 2 - 1));
    }
    return res * 4;
}
}