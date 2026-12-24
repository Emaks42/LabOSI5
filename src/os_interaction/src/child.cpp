#include "../include/child.h"

using namespace std;

void node_child(int my_id, int port, int ready_fd)
{
    void* ctx = zmq_ctx_new();
    if (!ctx) {
        std::stringstream error;
        error << "ZeroMQ ctx create error:" << strerror(errno);
        LogErr("zmq", error.str());
        close(ready_fd); 
        _exit(1); 
    }

    void* rep = zmq_socket(ctx, ZMQ_REP);
    if (!rep) {
        std::stringstream error;
        error << "ZeroMQ create socket error:" << strerror(errno);
        LogErr("zmq", error.str());
        zmq_ctx_term(ctx);
        close(ready_fd);
        _exit(1);
    }

    int linger = 0;
    zmq_setsockopt(rep, ZMQ_LINGER, &linger, sizeof(linger));

    string bind_addr = "tcp://127.0.0.1:" + to_string(port);
    if (zmq_bind(rep, bind_addr.c_str()) != 0) {
        std::stringstream error;
        error << "ZeroMQ bind error:" << strerror(errno);
        LogErr("zmq", error.str());
        zmq_close(rep);
        zmq_ctx_term(ctx);
        close(ready_fd);
        _exit(1);
    }

    char ok = '1';
    int res = write(ready_fd, &ok, 1);
    if (res < 0) {
        std::stringstream error;
        error << "Pipe write error:" << strerror(errno);
        LogErr("os/posix", error.str());
    }
    close(ready_fd);

    map<int, string> children;
    bool running = false;
    long long elapsed_ms = 0;
    chrono::steady_clock::time_point t0;

    auto exec_local = [&](const string& cmd) -> string {
        if (cmd == "ping")     return "pong";
        if (cmd == "shutdown") return "ok";

        if (cmd == "exec start") {
            if (!running) { t0 = chrono::steady_clock::now(); running = true; }
            return "Ok:" + to_string(my_id);
        }
        if (cmd == "exec stop") {
            if (running) {
                elapsed_ms += chrono::duration_cast<chrono::milliseconds>(
                    chrono::steady_clock::now() - t0).count();
                running = false;
            }
            return "Ok:" + to_string(my_id);
        }
        if (cmd == "exec time") {
            long long total = elapsed_ms;
            if (running) {
                total += chrono::duration_cast<chrono::milliseconds>(
                    chrono::steady_clock::now() - t0).count();
            }
            return "Ok:" + to_string(my_id) + ": " + to_string(total);
        }
        if (cmd.rfind("add_child ", 0) == 0) {
            istringstream iss(cmd.substr(10));
            int cid; string ep;
            if (iss >> cid >> ep) {
                children[cid] = ep;
                return "ok";
            }
            return "Error:" + to_string(my_id) + ": bad add_child";
        }
        return "Error:" + to_string(my_id) + ": Unknown command";
    };

    while (true) {
        char buf[ZMQ_BUF_SIZE];
        int n = zmq_recv(rep, buf, sizeof(buf) - 1, 0);
        if (n < 0) {
            std::stringstream error;
            error << "ZeroMQ recv error:" << strerror(errno);
            LogErr("zmq", error.str());
        }

        string message(buf, n);
        string reply;
        bool should_exit = false;

        if (message.rfind("route|", 0) != 0) {
            reply = "Error: " + to_string(my_id) + ": bad format";
        } else {
            size_t p2 = message.find('|', 6);
            if (p2 == string::npos) {
                reply = "Error: " + to_string(my_id) + ": bad format";
            } else {
                string path = message.substr(6, p2 - 6);
                string cmd  = message.substr(p2 + 1);

                if (path.empty()) {
                    reply = exec_local(cmd);
                    if (cmd == "shutdown") should_exit = true;
                } else {
                    size_t comma = path.find(',');
                    int next_; 
                    string rest;
                    if (comma == string::npos) {
                        next_ = stoi(path);
                        rest = "";
                    } else {
                        next_ = stoi(path.substr(0, comma));
                        rest = path.substr(comma + 1);
                    }

                    auto it = children.find(next_);
                    if (it == children.end()) {
                        reply = "__UNREACHABLE__";
                    } else {
                        string fwd_msg = "route|" + rest + "|" + cmd;
                        string fwd_rep;
                        if (zmq_roundtrip(ctx, it->second, fwd_msg,
                                          fwd_rep, 3000)) {
                            reply = fwd_rep;
                        } else {
                            reply = "__UNREACHABLE__";
                        }
                    }
                }
            }
        }

        int res_ = zmq_send(rep, reply.data(), reply.size(), 0);
        if (res_ < 0) {
            std::stringstream error;
            error << "ZeroMQ send error:" << strerror(errno);
            LogErr("zmq", error.str());
        }
        if (should_exit) break;
    }

    int res__{};
    res__ = zmq_close(rep);
    if (res__ < 0) {
        std::stringstream error;
        error << "ZeroMQ close sock error:" << strerror(errno);
        LogErr("zmq", error.str());
    }
    res__ = zmq_ctx_term(ctx);
    if (res__ < 0) {
        std::stringstream error;
        error << "ZeroMQ context terminate error:" << strerror(errno);
        LogErr("zmq", error.str());
    }
    _exit(0);
}