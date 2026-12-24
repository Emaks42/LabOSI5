#include "../include/routing.h"

void sleep_ms(long ms) {
    if (ms <= 0) return;
    struct timespec ts, rem;
    ts.tv_sec  =  ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    while (nanosleep(&ts, &rem) == -1 && errno == EINTR) {
        ts = rem;
    }
}

vector<int> build_path(const map<int, NodeInfo>& nodes, int target) {
    vector<int> path;
    int cur = target;
    while (cur != -1) {
        auto it = nodes.find(cur);
        if (it == nodes.end()) return {};
        path.push_back(cur);
        cur = it->second.parent_id;
    }
    reverse(path.begin(), path.end());
    return path;
}

string join_from(const vector<int>& path, size_t start) {
    string s;
    for (size_t i = start; i < path.size(); ++i) {
        if (i > start) s += ",";
        s += to_string(path[i]);
    }
    return s;
}

bool zmq_roundtrip(void* ctx, const string& endpoint, const string& req, string& rep, int timeout_ms) {
    void* sock = zmq_socket(ctx, ZMQ_REQ);
    if (!sock) {
        std::stringstream error;
        error << "ZeroMQ create socket error:" << strerror(errno);
        LogErr("zmq", error.str());
        zmq_ctx_term(ctx);
        _exit(1);
    }

    int linger = 0;
    int res__{};
    res__ = zmq_setsockopt(sock, ZMQ_LINGER, &linger, sizeof(linger));
    if (res__ < 0) {
        std::stringstream error;
        error << "ZeroMQ setsockopt error:" << strerror(errno);
        LogErr("zmq", error.str());
    }

    res__ = zmq_setsockopt(sock, ZMQ_RCVTIMEO, &timeout_ms, sizeof(timeout_ms));
    if (res__ < 0) {
        std::stringstream error;
        error << "ZeroMQ setsockopt error:" << strerror(errno);
        LogErr("zmq", error.str());
    }
    res__ = zmq_setsockopt(sock, ZMQ_SNDTIMEO, &timeout_ms, sizeof(timeout_ms));
    if (res__ < 0) {
        std::stringstream error;
        error << "ZeroMQ setsockopt error:" << strerror(errno);
        LogErr("zmq", error.str());
    }

    if (zmq_connect(sock, endpoint.c_str()) != 0) {
        zmq_close(sock);
        return false;
    }

    if (zmq_send(sock, req.data(), req.size(), 0) < 0) {
        zmq_close(sock);
        return false;
    }

    char buf[ZMQ_BUF_SIZE];
    int n = zmq_recv(sock, buf, sizeof(buf) - 1, 0);
    zmq_close(sock);

    if (n < 0) {
        std::stringstream error;
        error << "ZeroMQ recv error:" << strerror(errno);
        LogErr("zmq", error.str());
        return false;
    }

    rep.assign(buf, n);
    return true;
}

bool send_routed(void* ctx, PMutex& nodes_mtx, map<int, NodeInfo>& nodes, int target_id, const string& cmd, string& reply, int timeout_ms) {
    string endpoint, message;

    {
        PLock lk(nodes_mtx);

        auto path = build_path(nodes, target_id);
        if (path.empty()) return false;

        for (int id : path) {
            auto it = nodes.find(id);
            if (it == nodes.end()) return false;
            if (!it->second.alive) return false;

            int status;
            pid_t r = waitpid(it->second.pid, &status, WNOHANG);
            if (r == it->second.pid) {
                it->second.alive = false;
                return false;
            }
            if (r == -1 && errno == ECHILD) {
                it->second.alive = false;
                return false;
            }
        }

        auto it = nodes.find(path[0]);
        if (it == nodes.end()) return false;
        endpoint = it->second.endpoint;
        message  = "route|" + join_from(path, 1) + "|" + cmd;
    }

    return zmq_roundtrip(ctx, endpoint, message, reply, timeout_ms);
}

void kill_sublist(PMutex& nodes_mtx, map<int, NodeInfo>& nodes, int root_id) {
    vector<pair<pid_t,int>> victims;
    {
        PLock lk(nodes_mtx);
        set<int> seen;
        vector<int> st = {root_id};
        while (!st.empty()) {
            int cur = st.back(); st.pop_back();
            if (seen.count(cur)) continue;
            seen.insert(cur);
            auto it = nodes.find(cur);
            if (it == nodes.end()) continue;
            victims.push_back({it->second.pid, cur});
            for (int c : it->second.children) st.push_back(c);
        }
    }

    for (auto& v : victims) kill(v.first, SIGKILL);

    for (auto& v : victims) {
        for (int i = 0; i < 200; ++i) {
            pid_t r = waitpid(v.first, nullptr, WNOHANG);
            if (r != 0) break;
            sleep_ms(5);
        }
    }

    {
        PLock lk(nodes_mtx);
        for (auto& v : victims) nodes.erase(v.second);
    }
}