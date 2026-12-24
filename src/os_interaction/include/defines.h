#pragma once

#include <zmq.h>

#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

#include <iostream>
#include <sstream>
#include <string>
#include <map>
#include <set>
#include <vector>
#include <memory>
#include <algorithm>
#include <cstring>
#include <chrono>

static const int ZMQ_BUF_SIZE = 4096;

#define all(v) v.begin(), v.end()