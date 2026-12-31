// POSIX (Linux) platform layer of `mg_repo_check offline-probe` (MG-988); see offline_probe_os.h. CMake builds
// this file instead of offline_probe_os_windows.cpp off Windows. The connection rows come from /proc/net/tcp, tcp6, udp
// and udp6 (address and port fields in the kernel's hex layout, the socket inode mapped to its owning process through
// the socket:[inode] links under /proc/<pid>/fd); the process tree comes from the parent field of /proc/<pid>/stat
// (Linux reparents orphans, so no creation-time rule is needed); the child is started with fork/execve and its own
// pipes; the proxy sink and the self-test helpers use BSD sockets on 127.0.0.1. No root rights, no firewall rules and
// no network contact beyond loopback. A /proc table that cannot be read reports the observer unavailable (exit 2),
// never a clean result. Sockets of other users' processes, whose fd links cannot be read, are reported with pid 0.
// macOS (docs/lab/macos.md MAC-SEC-002) has no /proc: there the rows come from libproc (proc_listallpids, the socket
// descriptors of each process with PROC_PIDLISTFDS and their addresses with PROC_PIDFDSOCKETINFO) and the process tree
// from PROC_PIDTBSDINFO (orphans are reparented to launchd, so the same rule applies). Without root rights macOS shows
// only the current user's processes; their rows are complete, other users' sockets are not listed. The child, the proxy
// sink and the helpers are the same BSD code on both systems.
#include "offline_probe_os.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <libproc.h>
#include <mach-o/dyld.h>
#include <netinet/tcp_fsm.h>
#include <sys/proc_info.h>
#endif

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <thread>

extern char** environ;

namespace mg::repo_check::offline {

namespace {

namespace fs = std::filesystem;

#if !defined(__APPLE__)
// Linux TCP states (include/net/tcp_states.h) under the names the Windows layer reports.
std::string tcpState(unsigned st) {
    switch (st) {
        case 0x01: return "ESTABLISHED";
        case 0x02: return "SYN_SENT";
        case 0x03: return "SYN_RCVD";
        case 0x04: return "FIN_WAIT1";
        case 0x05: return "FIN_WAIT2";
        case 0x06: return "TIME_WAIT";
        case 0x07: return "CLOSED";
        case 0x08: return "CLOSE_WAIT";
        case 0x09: return "LAST_ACK";
        case 0x0A: return "LISTEN";
        case 0x0B: return "CLOSING";
        case 0x0C: return "SYN_RCVD";  // TCP_NEW_SYN_RECV
        default: return std::to_string(st);
    }
}

// The kernel prints each 32-bit word of an address with %08X of its in-memory (network order) value read as a host
// integer; copying the parsed host integer back to memory restores the network byte order.
bool hexWords(const std::string& hex, unsigned char* out, std::size_t words) {
    if (hex.size() != words * 8) return false;
    for (std::size_t w = 0; w < words; ++w) {
        char* end = nullptr;
        const std::string part = hex.substr(w * 8, 8);
        const unsigned long v = std::strtoul(part.c_str(), &end, 16);
        if (!end || *end) return false;
        const auto v32 = static_cast<std::uint32_t>(v);
        std::memcpy(out + w * 4, &v32, 4);
    }
    return true;
}
#endif

std::string ip4(const unsigned char* b) {
    return std::to_string(b[0]) + "." + std::to_string(b[1]) + "." + std::to_string(b[2]) + "." + std::to_string(b[3]);
}

// str(ipaddress.IPv6Address(b)) of Python 3.12 (same rule as the Windows layer).
std::string ip6(const unsigned char* b) {
    unsigned h[8];
    for (int i = 0; i < 8; ++i) h[i] = (static_cast<unsigned>(b[2 * i]) << 8) | b[2 * i + 1];
    int bestStart = -1, bestLen = 0;
    for (int i = 0; i < 8;) {
        if (h[i] != 0) {
            ++i;
            continue;
        }
        int j = i;
        while (j < 8 && h[j] == 0) ++j;
        if (j - i > bestLen) {
            bestStart = i;
            bestLen = j - i;
        }
        i = j;
    }
    if (bestLen < 2) bestStart = -1;
    std::string out;
    char buf[8];
    for (int i = 0; i < 8; ++i) {
        if (i == bestStart) {
            out += "::";
            i += bestLen - 1;
            continue;
        }
        if (!out.empty() && out.back() != ':') out += ':';
        std::snprintf(buf, sizeof buf, "%x", h[i]);
        out += buf;
    }
    return out;
}

#if !defined(__APPLE__)
// "ADDR:PORT" of a /proc/net table into (text address, port).
bool endpoint(const std::string& field, bool v6, std::string& addr, int& port) {
    const auto colon = field.find(':');
    if (colon == std::string::npos) return false;
    unsigned char b[16];
    if (!hexWords(field.substr(0, colon), b, v6 ? 4 : 1)) return false;
    addr = v6 ? ip6(b) : ip4(b);
    char* end = nullptr;
    const std::string p = field.substr(colon + 1);
    port = static_cast<int>(std::strtol(p.c_str(), &end, 16));
    return end && !*end;
}

bool numeric(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    return true;
}

// socket inode -> owning pid, from the readable fd links of every process.
std::map<unsigned long, unsigned long> socketOwners() {
    std::map<unsigned long, unsigned long> owners;
    std::error_code ec;
    for (fs::directory_iterator it("/proc", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (!numeric(name)) continue;
        const unsigned long pid = std::strtoul(name.c_str(), nullptr, 10);
        std::error_code ec2;
        for (fs::directory_iterator fd(it->path() / "fd", ec2), fend; !ec2 && fd != fend; fd.increment(ec2)) {
            char buf[64];
            const ssize_t n = readlink(fd->path().c_str(), buf, sizeof buf - 1);
            if (n <= 0) continue;
            buf[n] = '\0';
            unsigned long inode = 0;
            if (std::sscanf(buf, "socket:[%lu]", &inode) == 1) owners.emplace(inode, pid);
        }
    }
    return owners;
}

void readTable(const char* path, const std::string& proto, bool tcp, bool v6, const std::map<unsigned long, unsigned long>& owners,
               std::vector<Row>& out) {
    std::ifstream in(path);
    if (!in) throw Unavailable(std::string("cannot read ") + path);
    std::string line;
    std::getline(in, line);  // header
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string sl, local, remote, st, txrx, trwhen, retr, uid, timeout, inode;
        if (!(ss >> sl >> local >> remote >> st >> txrx >> trwhen >> retr >> uid >> timeout >> inode)) continue;
        Row r;
        r.proto = proto;
        if (!endpoint(local, v6, r.local, r.lport)) continue;
        if (tcp) {
            if (!endpoint(remote, v6, r.remote, r.rport)) continue;
            r.state = tcpState(static_cast<unsigned>(std::strtoul(st.c_str(), nullptr, 16)));
        }
        const unsigned long ino = std::strtoul(inode.c_str(), nullptr, 10);
        const auto it = owners.find(ino);
        r.pid = it == owners.end() ? 0 : it->second;
        out.push_back(std::move(r));
    }
}
#else
// BSD TCP states (netinet/tcp_fsm.h) under the names the Windows layer reports.
std::string tcpState(int st) {
    switch (st) {
        case TCPS_CLOSED: return "CLOSED";
        case TCPS_LISTEN: return "LISTEN";
        case TCPS_SYN_SENT: return "SYN_SENT";
        case TCPS_SYN_RECEIVED: return "SYN_RCVD";
        case TCPS_ESTABLISHED: return "ESTABLISHED";
        case TCPS_CLOSE_WAIT: return "CLOSE_WAIT";
        case TCPS_FIN_WAIT_1: return "FIN_WAIT1";
        case TCPS_CLOSING: return "CLOSING";
        case TCPS_LAST_ACK: return "LAST_ACK";
        case TCPS_FIN_WAIT_2: return "FIN_WAIT2";
        case TCPS_TIME_WAIT: return "TIME_WAIT";
        default: return std::to_string(st);
    }
}

// Every pid libproc lists (the list may grow between the two calls, hence the headroom).
std::vector<pid_t> allPids() {
    const int n = proc_listallpids(nullptr, 0);
    if (n <= 0) return {};
    std::vector<pid_t> pids(static_cast<std::size_t>(n) + 64);
    const int got = proc_listallpids(pids.data(), static_cast<int>(pids.size() * sizeof(pid_t)));
    pids.resize(got > 0 ? static_cast<std::size_t>(got) : 0);
    return pids;
}

std::string addrText(const in_sockinfo& in, bool local, bool v6) {
    if (v6 && !(in.insi_vflag & INI_IPV4)) return ip6(local ? in.insi_laddr.ina_6.s6_addr : in.insi_faddr.ina_6.s6_addr);
    const in_addr a = local ? in.insi_laddr.ina_46.i46a_addr4 : in.insi_faddr.ina_46.i46a_addr4;
    return ip4(reinterpret_cast<const unsigned char*>(&a));
}

// The TCP and UDP sockets of one process (none when its descriptors cannot be read).
void socketsOf(pid_t pid, std::vector<Row>& out) {
    const int bytes = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, nullptr, 0);
    if (bytes <= 0) return;
    std::vector<proc_fdinfo> fds(static_cast<std::size_t>(bytes) / sizeof(proc_fdinfo) + 16);
    const int got = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, fds.data(), static_cast<int>(fds.size() * sizeof(proc_fdinfo)));
    if (got <= 0) return;
    fds.resize(static_cast<std::size_t>(got) / sizeof(proc_fdinfo));
    for (const auto& fd : fds) {
        if (fd.proc_fdtype != PROX_FDTYPE_SOCKET) continue;
        socket_fdinfo si{};
        if (proc_pidfdinfo(pid, fd.proc_fd, PROC_PIDFDSOCKETINFO, &si, sizeof si) != static_cast<int>(sizeof si)) continue;
        const int family = si.psi.soi_family;
        if (family != AF_INET && family != AF_INET6) continue;
        const bool tcp = si.psi.soi_kind == SOCKINFO_TCP;
        if (!tcp && !(si.psi.soi_kind == SOCKINFO_IN && si.psi.soi_protocol == IPPROTO_UDP)) continue;
        const in_sockinfo& in = tcp ? si.psi.soi_proto.pri_tcp.tcpsi_ini : si.psi.soi_proto.pri_in;
        const bool v6 = family == AF_INET6;
        Row r;
        r.proto = std::string(tcp ? "tcp" : "udp") + (v6 ? "6" : "4");
        r.pid = static_cast<unsigned long>(pid);
        r.local = addrText(in, true, v6);
        r.lport = ntohs(static_cast<std::uint16_t>(in.insi_lport));
        if (tcp) {
            r.remote = addrText(in, false, v6);
            r.rport = ntohs(static_cast<std::uint16_t>(in.insi_fport));
            r.state = tcpState(si.psi.soi_proto.pri_tcp.tcpsi_state);
        }
        out.push_back(std::move(r));
    }
}
#endif

// Close-on-exec descriptors. Linux has the atomic SOCK_CLOEXEC, pipe2 and accept4; macOS has none of them, so there
// the flag is set right after creation (the probe starts its child only from this thread).
int setCloexec(int fd) {
    if (fd >= 0) fcntl(fd, F_SETFD, fcntl(fd, F_GETFD) | FD_CLOEXEC);
    return fd;
}
int cloexecSocket(int domain, int type, int protocol) {
#if defined(SOCK_CLOEXEC)
    return socket(domain, type | SOCK_CLOEXEC, protocol);
#else
    return setCloexec(socket(domain, type, protocol));
#endif
}
int cloexecPipe(int fds[2]) {
#if defined(SOCK_CLOEXEC)
    return pipe2(fds, O_CLOEXEC);
#else
    if (pipe(fds) != 0) return -1;
    setCloexec(fds[0]);
    setCloexec(fds[1]);
    return 0;
#endif
}
int cloexecAccept(int s) {
#if defined(SOCK_CLOEXEC)
    return accept4(s, nullptr, nullptr, SOCK_CLOEXEC);
#else
    return setCloexec(accept(s, nullptr, nullptr));
#endif
}

int loopbackSocket() {
    const int s = cloexecSocket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s < 0) throw Unavailable("cannot create a loopback socket");
    return s;
}

sockaddr_in loopbackAddr(int p) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(static_cast<std::uint16_t>(p));
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

// argv[0] resolved against the parent's PATH (Python's subprocess with an explicit env does the same).
std::string resolveProgram(const std::string& prog) {
    if (prog.find('/') != std::string::npos) return prog;
    const char* path = std::getenv("PATH");
    std::string dirs = path ? path : "/usr/local/bin:/usr/bin:/bin";
    std::size_t start = 0;
    while (start <= dirs.size()) {
        const auto colon = dirs.find(':', start);
        std::string dir = dirs.substr(start, colon == std::string::npos ? std::string::npos : colon - start);
        if (dir.empty()) dir = ".";
        const std::string cand = dir + "/" + prog;
        if (access(cand.c_str(), X_OK) == 0) return cand;
        if (colon == std::string::npos) break;
        start = colon + 1;
    }
    return prog;
}

}  // namespace

// ---- Observer ------------------------------------------------------------------------------------------------------
struct Observer::Impl {};

namespace {
// An orphan gets a new parent here, so a parent id always names the living parent and no start time has to decide: every
// process counts as started at the same moment, which walkTree takes in. Only a child read just before its parent ended names
// an ended one; walkTree puts it into skipped.
StartTime sameMoment(unsigned long /*pid*/) { return 0ULL; }

std::optional<Parents> readParentsOnce() {
    Parents parents;
#if defined(__APPLE__)
    for (pid_t pid : allPids()) {
        proc_bsdinfo bi{};
        if (pid <= 0 || proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &bi, sizeof bi) != static_cast<int>(sizeof bi)) continue;
        parents.emplace_back(static_cast<unsigned long>(pid), static_cast<unsigned long>(bi.pbi_ppid));
    }
#else
    std::error_code ec;
    for (fs::directory_iterator it("/proc", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (!numeric(name)) continue;
        std::ifstream in(it->path() / "stat");
        std::string stat;
        if (!in || !std::getline(in, stat)) continue;
        const auto close = stat.rfind(')');  // the command name may contain spaces and parentheses
        if (close == std::string::npos) continue;
        std::istringstream ss(stat.substr(close + 1));
        std::string state;
        unsigned long ppid = 0;
        if (!(ss >> state >> ppid)) continue;
        parents.emplace_back(std::strtoul(name.c_str(), nullptr, 10), ppid);
    }
    if (ec) return std::nullopt;
#endif
    return parents;
}
}  // namespace

Parents Observer::parents() const {
    return parentsOf(planted_ ? planted_ : ReadParents(readParentsOnce), [] { std::this_thread::sleep_for(kTablePause); });
}

Walk Observer::descendants(unsigned long root, StartTime /*rootTime*/, const Walk& earlier) {
    return walkTree(root, sameMoment(root), parents(), sameMoment, earlier);
}

// So a number that comes back is not noticed here.
StartTime Observer::startOf(unsigned long pid) const { return sameMoment(pid); }

#if defined(__APPLE__)
Observer::Observer(ReadParents planted) : planted_(std::move(planted)), impl_(std::make_unique<Impl>()) {
    if (proc_listallpids(nullptr, 0) <= 0) throw Unavailable("libproc lists no processes");
}
Observer::~Observer() = default;

std::vector<Row> Observer::rows() {
    const auto pids = allPids();
    if (pids.empty()) throw Unavailable("libproc lists no processes");
    std::vector<Row> out;
    for (pid_t pid : pids)
        if (pid > 0) socketsOf(pid, out);
    return out;
}
#else
Observer::Observer(ReadParents planted) : planted_(std::move(planted)), impl_(std::make_unique<Impl>()) {
    if (access("/proc/net/tcp", R_OK) != 0) throw Unavailable("cannot read /proc/net/tcp");
}
Observer::~Observer() = default;

std::vector<Row> Observer::rows() {
    const auto owners = socketOwners();
    std::vector<Row> out;
    readTable("/proc/net/tcp", "tcp4", true, false, owners, out);
    readTable("/proc/net/tcp6", "tcp6", true, true, owners, out);
    readTable("/proc/net/udp", "udp4", false, false, owners, out);
    readTable("/proc/net/udp6", "udp6", false, true, owners, out);
    return out;
}
#endif

// ---- Child ---------------------------------------------------------------------------------------------------------
struct Child::Impl {
    pid_t pid = -1;
    int outRead = -1, errRead = -1;
    std::string out, err;
    std::thread outThread, errThread;
    bool joined = false;
    bool reaped = false;
    int status = 0;

    static void pump(int fd, std::string* dst) {
        char buf[65536];
        for (;;) {
            const ssize_t n = read(fd, buf, sizeof buf);
            if (n > 0) {
                dst->append(buf, static_cast<std::size_t>(n));
                continue;
            }
            if (n < 0 && errno == EINTR) continue;
            break;
        }
    }
    void join() {
        if (joined) return;
        if (outThread.joinable()) outThread.join();
        if (errThread.joinable()) errThread.join();
        joined = true;
    }
    bool reap(bool block) {
        if (reaped || pid <= 0) return true;
        for (;;) {
            const pid_t r = waitpid(pid, &status, block ? 0 : WNOHANG);
            if (r == pid) {
                reaped = true;
                return true;
            }
            if (r < 0 && errno == EINTR) continue;
            return r < 0;  // ECHILD: nothing left to wait for
        }
    }
    ~Impl() {
        if (pid > 0 && !reap(false)) {
            ::kill(pid, SIGKILL);
            reap(true);
        }
        join();
        if (outRead >= 0) close(outRead);
        if (errRead >= 0) close(errRead);
    }
};

Child::Child(const std::vector<std::string>& argv, const std::optional<Env>& env, const std::filesystem::path& cwd,
             const std::filesystem::path& stdinFile)
    : impl_(std::make_unique<Impl>()) {
    if (argv.empty()) throw std::runtime_error("cannot start an empty command");
    // Everything the child needs is prepared before fork.
    const std::string program = resolveProgram(argv[0]);
    std::vector<char*> args;
    for (const auto& a : argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);
    std::vector<std::string> envStrings;
    std::vector<char*> envp;
    if (env) {
        for (const auto& [k, v] : *env) envStrings.push_back(k + "=" + v);
        for (auto& s : envStrings) envp.push_back(s.data());
        envp.push_back(nullptr);
    }
    const std::string dir = cwd.empty() ? std::string() : cwd.string();
    const std::string inPath = stdinFile.empty() ? std::string("/dev/null") : stdinFile.string();

    int outPipe[2], errPipe[2], failPipe[2];
    if (cloexecPipe(outPipe) != 0) throw std::runtime_error("cannot create pipes");
    if (cloexecPipe(errPipe) != 0) {
        close(outPipe[0]);
        close(outPipe[1]);
        throw std::runtime_error("cannot create pipes");
    }
    if (cloexecPipe(failPipe) != 0) {
        for (int fd : {outPipe[0], outPipe[1], errPipe[0], errPipe[1]}) close(fd);
        throw std::runtime_error("cannot create pipes");
    }
    const pid_t pid = fork();
    if (pid < 0) {
        for (int fd : {outPipe[0], outPipe[1], errPipe[0], errPipe[1], failPipe[0], failPipe[1]}) close(fd);
        throw std::runtime_error("cannot start " + argv[0] + " (fork failed)");
    }
    if (pid == 0) {
        // child: only async-signal-safe calls until exec
        const int nul = open(inPath.c_str(), O_RDONLY);
        if (nul >= 0) dup2(nul, 0);
        dup2(outPipe[1], 1);
        dup2(errPipe[1], 2);
        if (!dir.empty() && chdir(dir.c_str()) != 0) {
            const int e = errno;
            (void)!write(failPipe[1], &e, sizeof e);
            _exit(127);
        }
        if (env) execve(program.c_str(), args.data(), envp.data());
        else execv(program.c_str(), args.data());
        const int e = errno;
        (void)!write(failPipe[1], &e, sizeof e);
        _exit(127);
    }
    close(outPipe[1]);
    close(errPipe[1]);
    close(failPipe[1]);
    impl_->pid = pid;
    impl_->outRead = outPipe[0];
    impl_->errRead = errPipe[0];
    int childErrno = 0;
    ssize_t n;
    do {
        n = read(failPipe[0], &childErrno, sizeof childErrno);
    } while (n < 0 && errno == EINTR);
    close(failPipe[0]);
    if (n == static_cast<ssize_t>(sizeof childErrno)) {
        impl_->reap(true);
        impl_->pid = -1;
        throw std::runtime_error("cannot start " + argv[0] + " (error " + std::to_string(childErrno) + ")");
    }
    impl_->outThread = std::thread(&Impl::pump, impl_->outRead, &impl_->out);
    impl_->errThread = std::thread(&Impl::pump, impl_->errRead, &impl_->err);
}

Child::~Child() = default;

unsigned long Child::pid() const { return impl_->pid > 0 ? static_cast<unsigned long>(impl_->pid) : 0; }

StartTime Child::startTime() const { return sameMoment(pid()); }

bool Child::wait(double seconds) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds <= 0 ? 0 : seconds);
    for (;;) {
        if (impl_->reap(false)) return true;
        if (std::chrono::steady_clock::now() >= deadline) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void Child::kill() {
    if (impl_->pid > 0 && !impl_->reaped) ::kill(impl_->pid, SIGKILL);
    impl_->reap(true);
}

// Python's returncode: the exit status, or minus the signal number.
long long Child::exitCode() const {
    if (!impl_->reaped) return -1;
    if (WIFEXITED(impl_->status)) return WEXITSTATUS(impl_->status);
    if (WIFSIGNALED(impl_->status)) return -static_cast<long long>(WTERMSIG(impl_->status));
    return -1;
}

std::string Child::out() {
    impl_->join();
    return impl_->out;
}

std::string Child::err() {
    impl_->join();
    return impl_->err;
}

// ---- ProxySink -----------------------------------------------------------------------------------------------------
struct ProxySink::Impl {
    int sock = -1;
    int port = 0;
    std::atomic<int> attempts{0};
    std::atomic<bool> stop{false};
    std::vector<int> held;  // used by the thread, and by the destructor after it has ended
    std::thread th;
};

ProxySink::ProxySink(bool hold) : impl_(std::make_unique<Impl>()) {
    impl_->sock = loopbackSocket();
    sockaddr_in a = loopbackAddr(0);
    if (bind(impl_->sock, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(impl_->sock, 16) != 0) {
        close(impl_->sock);
        throw Unavailable("cannot listen on loopback");
    }
    socklen_t len = sizeof a;
    getsockname(impl_->sock, reinterpret_cast<sockaddr*>(&a), &len);
    impl_->port = ntohs(a.sin_port);
    Impl* p = impl_.get();
    impl_->th = std::thread([p, hold] {
        while (!p->stop) {
            pollfd pf{p->sock, POLLIN, 0};
            if (poll(&pf, 1, 100) <= 0) continue;
            const int c = cloexecAccept(p->sock);
            if (c < 0) continue;
            ++p->attempts;
            if (hold) p->held.push_back(c);
            else close(c);
        }
    });
}

ProxySink::~ProxySink() {
    impl_->stop = true;
    if (impl_->th.joinable()) impl_->th.join();
    for (const int c : impl_->held) close(c);
    close(impl_->sock);
}

int ProxySink::port() const { return impl_->port; }
int ProxySink::attempts() const { return impl_->attempts; }

// ---- environment and helpers ---------------------------------------------------------------------------------------
Env currentEnvironment() {  // names keep their case (Python os.environ on POSIX)
    Env env;
    for (char** e = environ; e && *e; ++e) {
        const std::string entry = *e;
        const auto eq = entry.find('=');
        if (eq == std::string::npos || eq == 0) continue;
        env.emplace_back(entry.substr(0, eq), entry.substr(eq + 1));
    }
    return env;
}

std::string selfPath() {
#if defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string image(size, '\0');
    if (size == 0 || _NSGetExecutablePath(image.data(), &size) != 0) return std::string();
    std::error_code ec;
    const fs::path p = fs::canonical(fs::path(image.c_str()), ec);
#else
    std::error_code ec;
    const fs::path p = fs::read_symlink("/proc/self/exe", ec);
#endif
    return ec ? std::string() : p.string();
}

char pathSeparator() { return ':'; }

int childSeeded() {
    const int s = loopbackSocket();
    sockaddr_in a = loopbackAddr(0);
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(s, 1) != 0) return 1;
    socklen_t len = sizeof a;
    getsockname(s, reinterpret_cast<sockaddr*>(&a), &len);
    const int c = loopbackSocket();
    if (connect(c, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return 1;
    const int acc = accept(s, nullptr, nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    close(c);
    if (acc >= 0) close(acc);
    close(s);
    return 0;
}

bool connectOnce(int p, double timeoutSeconds) {
    const int c = loopbackSocket();
    sockaddr_in a = loopbackAddr(p);
    if (connect(c, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) {
        close(c);
        return false;
    }
    timeval tv{};
    tv.tv_sec = static_cast<time_t>(timeoutSeconds);
    tv.tv_usec = static_cast<suseconds_t>((timeoutSeconds - static_cast<double>(tv.tv_sec)) * 1e6);
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    char b;
    (void)recv(c, &b, 1, 0);  // the sink closes at once; a reset or a timeout ends the read as well
    close(c);
    return true;
}

bool connectHold(int p, double seconds) {
    const int c = loopbackSocket();
    sockaddr_in a = loopbackAddr(p);
    const bool connected = connect(c, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0;
    if (connected) std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0)));
    close(c);
    return connected;
}

int childBound(double seconds) {
    const auto s = loopbackSocket();
    sockaddr_in a = loopbackAddr(0);
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return 1;
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0)));
    close(s);
    return 0;
}

}  // namespace mg::repo_check::offline
