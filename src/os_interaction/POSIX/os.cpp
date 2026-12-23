#include "os.h"
#include "logs.h"


using namespace os;

#define SYS_CALL_AND_LOG(call)                                                        \
    do {                                                                              \
        int RES = call;                                                               \
        if (RES == -1) {                                                              \
            std::stringstream error;                                                  \
            error << #call << " failed. Error: " << strerror(errno);                  \
            LogErr("os/posix", error.str());                                          \
        }                                                                             \
    } while (0)

Library::Library(const std::string& name) {
    void* lib_ = dlopen(name.data(), RTLD_LOCAL | RTLD_LAZY);
    if (lib_ == NULL) {
        std::stringstream error;
        error << "Library open failed. Error: " << dlerror();
        LogErr("os/posix", error.str());
    }
    lib = lib_;
}

void* Library::load_function(const std::string& func_name) {
    void* res = (void*)dlsym(lib, func_name.data());
    if (res == NULL) {
        std::stringstream error;
        error << "Load function failed. Error: " << dlerror();
        LogErr("os/posix", error.str());
    }
    return res;
}

Library::~Library() {
    SYS_CALL_AND_LOG(dlclose(lib));
}