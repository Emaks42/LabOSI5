#pragma once
#include "defines.h"
#include "mutex.h"

using namespace std;

struct NodeInfo {
    pid_t pid;
    int port;
    int parent_id;
    set<int> children;
    string endpoint;
    bool alive = true;
};

vector<int> build_path(const map<int, NodeInfo>& nodes, int target);
string join_from(const vector<int>& path, size_t start);
bool zmq_roundtrip(void* ctx, const string& endpoint, const string& req, string& rep, int timeout_ms);
void kill_sublist(PMutex& nodes_mtx, map<int, NodeInfo>& nodes, int root_id);
bool send_routed(void* ctx, PMutex& nodes_mtx, map<int, NodeInfo>& nodes, int target_id, const string& cmd, string& reply, int timeout_ms = 3000);
void sleep_ms(long ms);