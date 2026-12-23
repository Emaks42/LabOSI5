#pragma once

#include "defines.h"

using BYTE = unsigned char;

namespace os {

class Library {
    void* lib;
public:
    Library(const std::string&);
    void* load_function(const std::string&);
    ~Library();
};


} // namespace