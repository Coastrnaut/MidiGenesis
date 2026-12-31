#pragma once
// Platform layer of `mg_repo_check offline-probe` (MG-857). The offline proof has to read the operating
// system's connection tables (TCP and UDP rows with their owning process) and its process tree, start the watched
// program with captured output, and run a loopback proxy sink. Standard C++ offers none of that, so this interface is
// the one place where the tooling depends on the operating system (reversible lead decision, plan A1): the Windows
// implementation in offline_probe_os_windows.cpp uses the same system calls the former scripts/offline_probe.py made
// through ctypes; the POSIX implementation in offline_probe_os_posix.cpp (MG-988) reads /proc on Linux, and reports the
// observer unavailable (exit 2) when the /proc tables cannot be read.
#include <chrono>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mg::repo_check::offline {

// The connection tables cannot be read; never treated as a clean result.
struct Unavailable : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Row {
    std::string proto;  // tcp4 | tcp6 | udp4 | udp6
    unsigned long pid = 0;
    std::string state;  // TCP state name ("" for UDP)
    std::string local;
    int lport = 0;
    std::string remote;  // "" for UDP
    int rport = 0;
};

// A process start time in the host's own unit; empty when it cannot be read (the process has ended or is protected).
using StartTime = std::optional<unsigned long long>;

// The machine's processes as (pid, parent pid); one reading is empty when the host gave no whole table.
using Parents = std::vector<std::pair<unsigned long, unsigned long>>;
using ReadParents = std::function<std::optional<Parents>()>;
constexpr int kTableTries = 10;                        // together with the pause about one regular interval of the walks
constexpr std::chrono::milliseconds kTablePause{5};

// The process table, asked for again at once when a reading fails. Without it nobody knows what the program started, so when it
// stays unreadable for kTableTries readings the observer is unavailable, as it is when the connection tables cannot be read.
inline Parents parentsOf(const ReadParents& readOnce, const std::function<void()>& pause) {
    for (int i = 0; i < kTableTries; ++i) {
        if (i > 0) pause();
        if (auto parents = readOnce(); parents && !parents->empty()) return std::move(*parents);
    }
    throw Unavailable("cannot read the process table (" + std::to_string(kTableTries) + " tries)");
}

struct Walk {
    std::set<unsigned long> pids;     // the root and every descendant taken in
    std::set<unsigned long> skipped;  // may belong to the tree: the start times leave a doubt about it or about one above it
    std::map<unsigned long, unsigned long long> started{};  // the start time of each descendant taken in
};

// The process tree below root, from (pid, parent pid) pairs. A parent id is reused, so an orphan of an older process can name
// a watched one. Of the processes that name one of the tree:
//   - one that started before the root is proven foreign, and is left out with everything below it;
//   - one whose parent is taken in, and that is known to have started no earlier than that parent, is taken in;
//   - every other one is in doubt and goes to skipped, and what is below it is judged by the same three rules.
// earlier is what former walks found: a process of it that has ended is no longer in the table, but what it started still
// names it, and is in doubt too. Pure, so the self-test can plant any table.
inline Walk walkTree(unsigned long root, StartTime rootTime, const Parents& parents,
                     const std::function<StartTime(unsigned long)>& startOf, const Walk& earlier = {}) {
    Walk w;
    w.pids.insert(root);
    std::set<unsigned long> ended;
    for (const auto* former : {&earlier.pids, &earlier.skipped}) ended.insert(former->begin(), former->end());
    for (const auto& row : parents) ended.erase(row.first);
    ended.erase(root);
    for (bool grew = true; grew;) {
        grew = false;
        for (const auto& [pid, ppid] : parents) {
            if (pid == ppid || w.pids.count(pid) || w.skipped.count(pid)) continue;
            const bool parentIn = w.pids.count(ppid) > 0;
            if (!parentIn && !w.skipped.count(ppid) && !ended.count(ppid)) continue;
            const StartTime own = startOf(pid);
            if (own && rootTime && *own < *rootTime) continue;
            const StartTime parent = !parentIn ? StartTime() : ppid == root ? rootTime : startOf(ppid);
            if (own && parent && *own >= *parent) {
                w.pids.insert(pid);
                w.started[pid] = *own;
            } else {
                w.skipped.insert(pid);
            }
            grew = true;
        }
    }
    return w;
}

class Observer {
public:
    explicit Observer(ReadParents planted = {});  // planted (self-test) stands for the host's process table; throws Unavailable
    ~Observer();
    Observer(const Observer&) = delete;
    Observer& operator=(const Observer&) = delete;
    std::vector<Row> rows();                            // every TCP/UDP row on the machine; throws Unavailable
    // root and its live descendants by walkTree; rootTime is Child::startTime of the watched program, earlier is what the
    // walks before this one found; throws Unavailable
    Walk descendants(unsigned long root, StartTime rootTime, const Walk& earlier);
    StartTime startOf(unsigned long pid) const;  // of the process that has this number now, as walkTree gets it

private:
    Parents parents() const;  // parentsOf over the planted table or the host's
    ReadParents planted_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

using Env = std::vector<std::pair<std::string, std::string>>;

class Child {
public:
    // Starts argv (argv[0] resolved like the C runtime / Python's subprocess: the parent's PATH); env nullopt
    // inherits the environment, an empty cwd inherits the folder. stdin is the null device, or the file stdinFile when
    // one is named (MG-951: the request of a studio call started by mg_evidence_poll exec). Throws std::runtime_error
    // when the program cannot be started.
    Child(const std::vector<std::string>& argv, const std::optional<Env>& env, const std::filesystem::path& cwd,
          const std::filesystem::path& stdinFile = {});
    ~Child();
    Child(const Child&) = delete;
    Child& operator=(const Child&) = delete;
    unsigned long pid() const;
    StartTime startTime() const;  // read through the handle this object holds, so also after the program has ended
    bool wait(double seconds);  // false on timeout
    void kill();                // terminate with exit code 1 (Python Popen.kill) and wait
    long long exitCode() const;
    std::string out();  // all captured stdout bytes (after the program ended)
    std::string err();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Loopback TCP listener that counts every connection and closes it at once, or, with hold, when the sink is destroyed.
class ProxySink {
public:
    explicit ProxySink(bool hold = false);  // binds 127.0.0.1:0 and starts accepting; throws Unavailable
    ~ProxySink();
    ProxySink(const ProxySink&) = delete;
    ProxySink& operator=(const ProxySink&) = delete;
    int port() const;
    int attempts() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

Env currentEnvironment();  // names upper-cased on Windows (Python os.environ)
std::string selfPath();    // path of this program
char pathSeparator();      // os.pathsep
// Helper programs for the self-test and the CTest driver (replace the Python one-liners of the old tests).
int childSeeded();                    // listens on loopback, connects to itself, holds both sockets 0.4 s
bool connectOnce(int port, double timeoutSeconds);  // one loopback connection to port (then reads until closed)
bool connectHold(int port, double seconds);         // one loopback connection to port, held open for this long
// MG-915 (mg_evidence_poll self-test): binds a TCP socket to a loopback port without listening and holds it
int childBound(double seconds);

}  // namespace mg::repo_check::offline
