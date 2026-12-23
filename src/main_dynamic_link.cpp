#include <iostream>
#include "os.h"

using namespace std;

#if defined(_WIN32) || defined(WIN32) || defined(__CYGWIN__) || defined(__MINGW32__) || defined(__BORLANDC__)
#define lib1_name "./liblab1_lib1.dll"
#define lib2_name "./liblab1_lib2.dll"
#elif defined(__unix__)
#define lib1_name "./liblab1_lib1.so"
#define lib2_name "./liblab1_lib2.so"
#endif

int main() {
    int inp = -2, a, b;
    os::Library lib1{lib1_name};
    os::Library lib2{lib2_name};
    auto GCF = (int (*)(int, int))lib1.load_function("GCF");
    auto Pi = (float (*)(int))lib1.load_function("Pi");
    int cur_lib = 1;
    while (inp != -1) {
        if (inp == 0) {
            if (cur_lib == 1) {
                cur_lib = 2;
                GCF = (int (*)(int, int))lib2.load_function("GCF");
                Pi = (float (*)(int))lib2.load_function("Pi");
            } else {
                cur_lib = 1;
                GCF = (int (*)(int, int))lib1.load_function("GCF");
                Pi = (float (*)(int))lib1.load_function("Pi");
            }
        } else if (inp == 1) {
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