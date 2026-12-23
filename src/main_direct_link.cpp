#include <iostream>
#include "lib.h"

using namespace std;

int main() {
    int inp = -2, a, b;
    while (inp != -1) {
        if (inp == 1) {
            cin >> a >> b;
            cout << GCF(a,b) << endl;
        } else if (inp == 2) {
            cin >> a;
            cout << Pi(a) << endl;
        }
        cout << "Введите команду:\n0 - сменить реализацию (недоступна в данной версии)\n1 - вычислить нод двух чисел\n2 - найти число пи используя определённое число членов ряда\n-1 - выход\n";
        cin >> inp;
    }
    return 0;
}