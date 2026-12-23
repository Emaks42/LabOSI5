#include "lib.h"

extern "C" {
int GCF(int a, int b) {
    for (int i = std::min(a, b); i > 0; --i) {
        if (a % i == 0 && b % i == 0) {
            return i;
        }
    }
    return 1;
}

float Pi(int k) {
    float res = 1;
    float u = 2, d = 1;
    for (int i = 0; i < k; ++i) {
        res *= u / d;
        if (i & 1) {
            u += 2;
        } else {
            d += 2;
        }
    }
    return res * 2;
}
}