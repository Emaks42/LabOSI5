#include "os.h"
#include "logs.h"


using namespace os;

#define SYS_CALL_AND_LOG(call)                                                         \
    do {                                                                               \
        BOOL RES = call;                                                               \
        if (RES == FALSE) {                                                            \
            std::stringstream error;                                                   \
            error << #call << " failed. Error code: 0x" << std::hex << GetLastError(); \
            LogErr("os/win_32", error.str());                                          \
        }                                                                              \
    } while (0)

Library::Library(const std::string& name) {
    void* lib_ = LoadLibraryW((LPCWSTR)(std::wstring(name.begin(), name.end()).data()));
    if (lib_ == NULL) {
        std::stringstream error;
        error << "Library open failed. Error code: 0x" << GetLastError();
        LogErr("os/win_32", error.str());
    }
    lib = lib_;
}

void* Library::load_function(const std::string& func_name) {
    void* res = (void*)GetProcAddress((HINSTANCE)lib, (LPCSTR)(func_name.data()));
    if (res == NULL) {
        std::stringstream error;
        error << "Load function failed. Error code: 0x" << GetLastError();
        LogErr("os/win_32", error.str());
    }
    return res;
}

Library::~Library() {
    SYS_CALL_AND_LOG(FreeLibrary((HINSTANCE)lib));
}