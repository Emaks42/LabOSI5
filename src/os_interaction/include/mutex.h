#pragma once

#include "defines.h"
#include "logs.h"

class PMutex {
public:
    PMutex() { pthread_mutex_init(&m_, nullptr); }
    ~PMutex() { 
        int res = pthread_mutex_destroy(&m_);
        if (res != 0) {
            std::stringstream error;
            error << "Mutex destroy error:" << strerror(res);
            LogErr("os/posix", error.str());
        }
    }
    void lock()   { 
        int res = pthread_mutex_lock(&m_);
        if (res != 0) {
            std::stringstream error;
            error << "Mutex lock error: " << strerror(res);
            LogErr("os/posix", error.str());
        } 
    }
    void unlock() { 
        int res = pthread_mutex_unlock(&m_);
        if (res != 0) {
            std::stringstream error;
            error << "Mutex unlock error: " << strerror(res);
            LogErr("os/posix", error.str());
        } 
    }

    PMutex(const PMutex&) = delete;
    PMutex& operator=(const PMutex&) = delete;
private:
    pthread_mutex_t m_;
};

class PLock {
public:
    explicit PLock(PMutex& m) : m_(m) { m_.lock(); }
    ~PLock() { m_.unlock(); }
    PLock(const PLock&) = delete;
    PLock& operator=(const PLock&) = delete;
private:
    PMutex& m_;
};