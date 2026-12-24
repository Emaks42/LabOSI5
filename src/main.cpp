#include "os_interaction/include/child.h"
#include "os_interaction/include/mutex.h"
#include "os_interaction/include/routing.h"

struct ExecArgs {
    void* ctx;
    PMutex* out_mtx;
    PMutex* nodes_mtx;
    map<int, NodeInfo>* nodes;
    int id;
    string exec_cmd;
    PMutex* exec_lock;
    int* active_execs;
    PMutex* execs_mtx;
};

void* exec_thread_fn(void* arg)
{
    unique_ptr<ExecArgs> a(static_cast<ExecArgs*>(arg));

    {
        PLock lk(*a->exec_lock);
        string rep;
        bool ok = send_routed(a->ctx, *a->nodes_mtx, *a->nodes, a->id,
                              a->exec_cmd, rep, 5000);
        PLock olk(*a->out_mtx);
        if (!ok || rep == "__UNREACHABLE__") {
            cout << "Error:" << a->id << ": Node is unavailable" << endl;
        } else {
            cout << rep << endl;
        }
    }

    {
        PLock lk(*a->execs_mtx);
        (*a->active_execs)--;
    }
    return nullptr;
}

int main() {
    void* ctx = zmq_ctx_new();
    if (!ctx) {
        std::stringstream error;
        error << "ZeroMQ ctx create error:" << strerror(errno);
        LogErr("zmq", error.str());
        return 1;
    }

    PMutex out_mtx;
    PMutex nodes_mtx;

    map<int, NodeInfo> nodes;
    map<int, PMutex> exec_locks;

    int active_execs = 0;
    PMutex execs_mtx;

    const int BASE_PORT = 5600;

    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        istringstream iss(line);
        string cmd;
        iss >> cmd;

        if (cmd == "create") {
            int id;
            if (!(iss >> id)) { cout << "Error: incorrect create" << endl; continue; }

            int parent = -1;
            string ps;
            if (iss >> ps) {
                try { parent = stoi(ps); } catch (...) { parent = -1; }
            }

            {
                PLock lk(nodes_mtx);
                if (nodes.count(id)) {
                    cout << "Error: Already exists" << endl; continue;
                }
                if (parent != -1 && !nodes.count(parent)) {
                    cout << "Error: Parent not found" << endl; continue;
                }
            }

            if (parent != -1) {
                string rep;
                bool ok = send_routed(ctx, nodes_mtx, nodes, parent,
                                      "ping", rep, 1000);
                if (!ok || rep != "pong") {
                    cout << "Error: Parent is unavailable" << endl; continue;
                }
            }

            int port = BASE_PORT + id;
            if (port < 1024 || port > 65535) {
                cout << "Error: Bad port" << endl; continue;
            }

            int fd[2];
            int res__ = pipe(fd);
            if (res__ != 0) {
                std::stringstream error;
                error << "Pipe write error:" << strerror(errno);
                LogErr("os/posix", error.str()); 
                continue;
            }

            pid_t pid = fork();
            if (pid < 0) {
                close(fd[0]); close(fd[1]);
                std::stringstream error;
                error << "Fork error:" << strerror(errno);
                LogErr("os/posix", error.str()); 
                continue;
            }

            if (pid == 0) {
                close(fd[0]);
                node_child(id, port, fd[1]);
            }

            close(fd[1]);

            char ready = 0;
            ssize_t n = read(fd[0], &ready, 1);
            close(fd[0]);

            if (n <= 0) {
                kill(pid, SIGKILL);
                waitpid(pid, nullptr, 0);
                cout << "Error: Node bind failed" << endl; continue;
            }

            NodeInfo ni;
            ni.pid = pid; ni.port = port; ni.parent_id = parent;
            ni.endpoint = "tcp://127.0.0.1:" + to_string(port);

            {
                PLock lk(nodes_mtx);
                nodes[id] = ni;
                if (parent != -1) nodes[parent].children.insert(id);
            }

            if (parent != -1) {
                string addmsg = "add_child " + to_string(id) + " " + ni.endpoint;
                string rep;
                bool ok = send_routed(ctx, nodes_mtx, nodes, parent,
                                      addmsg, rep, 2000);
                if (!ok || rep != "ok") {
                    kill(pid, SIGKILL); waitpid(pid, nullptr, 0);
                    PLock lk(nodes_mtx);
                    nodes.erase(id);
                    nodes[parent].children.erase(id);
                    cout << "Error: broken node communication" << endl; continue;
                }
            }

            cout << "Ok: " << pid << endl;
        }

        else if (cmd == "remove") {
            int id;
            if (!(iss >> id)) { cout << "Error: invalid remove" << endl; continue; }

            {
                PLock lk(nodes_mtx);
                if (!nodes.count(id)) { cout << "Error: Not found" << endl; continue; }
            }

            string rep;
            bool shutdown_ok = send_routed(ctx, nodes_mtx, nodes, id,
                                           "shutdown", rep, 2000);

            bool target_alive_now = false;
            {
                PLock lk(nodes_mtx);
                auto it = nodes.find(id);
                if (it == nodes.end()) {
                    cout << "Error: Node is unavailable" << endl; continue;
                }
                target_alive_now = it->second.alive;
            }

            if (target_alive_now && !shutdown_ok) {
                cout << "Error: Node is unavailable" << endl; continue;
            }

            kill_sublist(nodes_mtx, nodes, id);
            cout << "Ok" << endl;
        }

        else if (cmd == "exec") {
            int id;
            if (!(iss >> id)) { cout << "Error: invalid route" << endl; continue; }

            string sub;
            iss >> sub;
            if (sub != "start" && sub != "stop" && sub != "time") {
                cout << "Error: " << id << ": invalid command" << endl; continue;
            }

            {
                PLock lk(nodes_mtx);
                if (!nodes.count(id)) {
                    cout << "Error:" << id << ": Not found" << endl; continue;
                }
            }

            auto [it_lock, inserted] = exec_locks.try_emplace(id);
            PMutex* node_exec_lock = &it_lock->second;

            string exec_cmd = "exec " + sub;

            {
                PLock lk(execs_mtx);
                active_execs++;
            }

            ExecArgs* args = new ExecArgs{
                ctx, &out_mtx, &nodes_mtx, &nodes, id, exec_cmd,
                node_exec_lock, &active_execs, &execs_mtx
            };

            pthread_t tid;
            pthread_attr_t attr;
            pthread_attr_init(&attr);
            pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

            int rc = pthread_create(&tid, &attr, exec_thread_fn, args);
            pthread_attr_destroy(&attr);

            if (rc != 0) {
                delete args;
                PLock lk(execs_mtx);
                active_execs--;
                std::stringstream error;
                error << "Pthread create error:" << strerror(errno);
                LogErr("os/posix", error.str()); 
            }
        }

        else if (cmd == "ping") {
            int id;
            if (!(iss >> id)) { cout << "Error: incorrect ping" << endl; continue; }

            {
                PLock lk(nodes_mtx);
                if (!nodes.count(id)) { cout << "Error: Not found" << endl; continue; }
            }

            string rep;
            bool ok = send_routed(ctx, nodes_mtx, nodes, id, "ping", rep, 1000);
            if (ok && rep == "pong") cout << "Ok: 1" << endl;
            else                     cout << "Ok: 0" << endl;
        }

        else if (cmd == "exit" || cmd == "quit") break;
        else cout << "Error: unknown command" << endl;
    }

    while (true) {
        int n;
        { PLock lk(execs_mtx); n = active_execs; }
        if (n == 0) break;
        sleep_ms(50);
    }

    vector<pid_t> children_pids;
    {
        PLock lk(nodes_mtx);
        for (auto& kv : nodes) children_pids.push_back(kv.second.pid);
    }
    for (pid_t p : children_pids) kill(p, SIGKILL);
    for (pid_t p : children_pids) {
        for (int i = 0; i < 200; ++i) {
            if (waitpid(p, nullptr, WNOHANG) != 0) break;
            sleep_ms(5);
        }
    }

    int res__ = zmq_ctx_term(ctx);
    if (res__ < 0) {
        std::stringstream error;
        error << "ZeroMQ context terminate error:" << strerror(errno);
        LogErr("zmq", error.str());
    }
    return 0;
}