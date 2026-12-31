// Windows platform layer of `mg_repo_check offline-probe` (MG-857; MG-988: split from offline_probe_os.cpp, body
// unchanged, built only on Windows); see offline_probe_os.h. With its POSIX counterpart offline_probe_os_posix.cpp it is
// the only tooling code that calls the operating system directly (plan A1, allowlisted for the portability guard):
// Windows IP Helper tables (GetExtendedTcpTable / GetExtendedUdpTable with owner pid, layouts from tcpmib.h/udpmib.h),
// the Toolhelp process snapshot with process creation times, process creation with captured output, and Winsock for
// the loopback proxy sink and the self-test child. No administrator rights, firewall rules or drivers.
#include "offline_probe_os.h"

#include <atomic>
#include <chrono>
#include <thread>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <tlhelp32.h>

#include <cstdio>
#include <map>
#include <mutex>

namespace mg::repo_check::offline {

namespace {

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string narrow(const wchar_t* w, std::size_t len) {
    if (len == 0) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, static_cast<int>(len), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, static_cast<int>(len), s.data(), n, nullptr, nullptr);
    return s;
}

const char* tcpState(DWORD st) {
    static const char* names[] = {"", "CLOSED", "LISTEN", "SYN_SENT", "SYN_RCVD", "ESTABLISHED", "FIN_WAIT1",
                                  "FIN_WAIT2", "CLOSE_WAIT", "CLOSING", "LAST_ACK", "TIME_WAIT", "DELETE_TCB"};
    return st >= 1 && st <= 12 ? names[st] : nullptr;
}

int port(DWORD v) { return static_cast<int>(ntohs(static_cast<u_short>(v & 0xFFFF))); }

std::string ip4(DWORD v) {
    const auto* b = reinterpret_cast<const unsigned char*>(&v);  // network byte order in memory
    return std::to_string(b[0]) + "." + std::to_string(b[1]) + "." + std::to_string(b[2]) + "." + std::to_string(b[3]);
}

// str(ipaddress.IPv6Address(b)) of Python 3.12: lowercase hextets without leading zeros, the longest run (>1) of
// zero hextets compressed to "::" (the first one on a tie).
std::string ip6(const UCHAR* b) {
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

std::once_flag wsaOnce;
bool wsaOk = false;
void ensureWinsock() {
    std::call_once(wsaOnce, [] {
        WSADATA d;
        wsaOk = WSAStartup(MAKEWORD(2, 2), &d) == 0;
    });
    if (!wsaOk) throw Unavailable("cannot start Winsock");
}

SOCKET loopbackSocket() {
    ensureWinsock();
    SOCKET s = WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, nullptr, 0, WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT);
    if (s == INVALID_SOCKET) throw Unavailable("cannot create a loopback socket");
    return s;
}

sockaddr_in loopbackAddr(int p) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(static_cast<u_short>(p));
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

// subprocess.list2cmdline
std::string list2cmdline(const std::vector<std::string>& argv) {
    std::string result;
    for (const auto& arg : argv) {
        std::string bs;
        if (!result.empty()) result += ' ';
        const bool needquote = arg.find(' ') != std::string::npos || arg.find('\t') != std::string::npos || arg.empty();
        if (needquote) result += '"';
        for (char c : arg) {
            if (c == '\\') {
                bs += c;
            } else if (c == '"') {
                result += std::string(bs.size() * 2, '\\') + "\\\"";
                bs.clear();
            } else {
                if (!bs.empty()) {
                    result += bs;
                    bs.clear();
                }
                result += c;
            }
        }
        if (!bs.empty()) result += bs;
        if (needquote) {
            result += bs;
            result += '"';
        }
    }
    return result;
}

StartTime creationTimeOf(HANDLE process) {
    FILETIME t[4];
    if (!GetProcessTimes(process, &t[0], &t[1], &t[2], &t[3])) return std::nullopt;
    return (static_cast<unsigned long long>(t[0].dwHighDateTime) << 32) | t[0].dwLowDateTime;
}

StartTime creationTime(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return std::nullopt;
    const StartTime t = creationTimeOf(h);
    CloseHandle(h);
    return t;
}

std::optional<Parents> readParentsOnce() {  // in snapshot order
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE || !snap) return std::nullopt;
    Parents parents;
    PROCESSENTRY32W e{};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e)) parents.emplace_back(e.th32ProcessID, e.th32ParentProcessID);
    const bool whole = GetLastError() == ERROR_NO_MORE_FILES;
    CloseHandle(snap);
    return whole ? std::optional<Parents>(std::move(parents)) : std::nullopt;
}

}  // namespace

// ---- Observer ------------------------------------------------------------------------------------------------------
struct Observer::Impl {
    std::map<std::pair<int, ULONG>, std::vector<char>> bufs;

    std::vector<char>& raw(bool tcp, ULONG af) {
        auto& buf = bufs[{tcp ? 1 : 0, af}];
        DWORD size = buf.empty() ? 65536 : static_cast<DWORD>(buf.size());
        for (int i = 0; i < 8; ++i) {
            if (buf.size() < size) buf.resize(size);
            size = static_cast<DWORD>(buf.size());
            const DWORD rc = tcp ? GetExtendedTcpTable(buf.data(), &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0)
                                 : GetExtendedUdpTable(buf.data(), &size, FALSE, af, UDP_TABLE_OWNER_PID, 0);
            if (rc == NO_ERROR) return buf;
            if (rc != ERROR_INSUFFICIENT_BUFFER)
                throw Unavailable("IP Helper call failed with " + std::to_string(rc) + " (af=" + std::to_string(af == AF_INET ? 2 : 23) +
                                  ", class=" + std::to_string(tcp ? 5 : 1) + ")");
            size += 4096;
        }
        throw Unavailable("connection table kept growing");
    }
};

Observer::Observer(ReadParents planted) : planted_(std::move(planted)), impl_(std::make_unique<Impl>()) {}
Observer::~Observer() = default;

std::vector<Row> Observer::rows() {
    std::vector<Row> out;
    {
        const auto* t = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(impl_->raw(true, AF_INET).data());
        for (DWORD i = 0; i < t->dwNumEntries; ++i) {
            const auto& r = t->table[i];
            const char* st = tcpState(r.dwState);
            out.push_back({"tcp4", r.dwOwningPid, st ? st : std::to_string(r.dwState), ip4(r.dwLocalAddr), port(r.dwLocalPort),
                           ip4(r.dwRemoteAddr), port(r.dwRemotePort)});
        }
    }
    {
        const auto* t = reinterpret_cast<const MIB_TCP6TABLE_OWNER_PID*>(impl_->raw(true, AF_INET6).data());
        for (DWORD i = 0; i < t->dwNumEntries; ++i) {
            const auto& r = t->table[i];
            const char* st = tcpState(r.dwState);
            out.push_back({"tcp6", r.dwOwningPid, st ? st : std::to_string(r.dwState), ip6(r.ucLocalAddr), port(r.dwLocalPort),
                           ip6(r.ucRemoteAddr), port(r.dwRemotePort)});
        }
    }
    {
        const auto* t = reinterpret_cast<const MIB_UDPTABLE_OWNER_PID*>(impl_->raw(false, AF_INET).data());
        for (DWORD i = 0; i < t->dwNumEntries; ++i) {
            const auto& r = t->table[i];
            out.push_back({"udp4", r.dwOwningPid, "", ip4(r.dwLocalAddr), port(r.dwLocalPort), "", 0});
        }
    }
    {
        const auto* t = reinterpret_cast<const MIB_UDP6TABLE_OWNER_PID*>(impl_->raw(false, AF_INET6).data());
        for (DWORD i = 0; i < t->dwNumEntries; ++i) {
            const auto& r = t->table[i];
            out.push_back({"udp6", r.dwOwningPid, "", ip6(r.ucLocalAddr), port(r.dwLocalPort), "", 0});
        }
    }
    return out;
}

Parents Observer::parents() const {
    return parentsOf(planted_ ? planted_ : ReadParents(readParentsOnce), [] { std::this_thread::sleep_for(kTablePause); });
}

Walk Observer::descendants(unsigned long root, StartTime rootTime, const Walk& earlier) {
    // Windows does not reparent orphans: an unrelated older process can carry a parent id that has since been reused
    // for the watched program. walkTree compares the creation times. A process can end between the snapshot and the reading of
    // its time; walkTree then keeps it, and what it started, as skipped.
    std::map<unsigned long, StartTime> created;
    return walkTree(root, rootTime, parents(), [&](unsigned long p) {
        auto it = created.find(p);
        if (it == created.end()) it = created.emplace(p, creationTime(p)).first;
        return it->second;
    }, earlier);
}

StartTime Observer::startOf(unsigned long pid) const { return creationTime(pid); }

// ---- Child ---------------------------------------------------------------------------------------------------------
struct Child::Impl {
    PROCESS_INFORMATION pi{};
    HANDLE outRead = nullptr, errRead = nullptr;
    std::string out, err;
    std::thread outThread, errThread;
    bool joined = false;

    static void pump(HANDLE h, std::string* dst) {
        char buf[65536];
        DWORD n = 0;
        while (ReadFile(h, buf, sizeof buf, &n, nullptr) && n > 0) dst->append(buf, n);
    }
    void join() {
        if (joined) return;
        if (outThread.joinable()) outThread.join();
        if (errThread.joinable()) errThread.join();
        joined = true;
    }
    ~Impl() {
        if (pi.hProcess) {
            if (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT) {
                TerminateProcess(pi.hProcess, 1);
                WaitForSingleObject(pi.hProcess, 5000);
            }
        }
        join();
        if (outRead) CloseHandle(outRead);
        if (errRead) CloseHandle(errRead);
        if (pi.hThread) CloseHandle(pi.hThread);
        if (pi.hProcess) CloseHandle(pi.hProcess);
    }
};

Child::Child(const std::vector<std::string>& argv, const std::optional<Env>& env, const std::filesystem::path& cwd,
             const std::filesystem::path& stdinFile)
    : impl_(std::make_unique<Impl>()) {
    SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE outWrite = nullptr, errWrite = nullptr;
    if (!CreatePipe(&impl_->outRead, &outWrite, &sa, 0) || !CreatePipe(&impl_->errRead, &errWrite, &sa, 0))
        throw std::runtime_error("cannot create pipes");
    SetHandleInformation(impl_->outRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(impl_->errRead, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = CreateFileW(stdinFile.empty() ? L"NUL" : stdinFile.wstring().c_str(), GENERIC_READ,
                             FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    if (!stdinFile.empty() && nul == INVALID_HANDLE_VALUE) {
        CloseHandle(outWrite);
        CloseHandle(errWrite);
        throw std::runtime_error("cannot open the stdin file");
    }
    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = nul;
    si.hStdOutput = outWrite;
    si.hStdError = errWrite;
    std::wstring cmd = widen(list2cmdline(argv));
    std::wstring block;
    if (env) {
        for (const auto& [k, v] : *env) {
            block += widen(k + "=" + v);
            block.push_back(L'\0');
        }
        block.push_back(L'\0');
    }
    const std::wstring wcwd = cwd.empty() ? std::wstring() : cwd.wstring();
    const BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE, env ? CREATE_UNICODE_ENVIRONMENT : 0,
                                   env ? block.data() : nullptr, cwd.empty() ? nullptr : wcwd.c_str(), &si, &impl_->pi);
    const DWORD gle = GetLastError();
    CloseHandle(outWrite);
    CloseHandle(errWrite);
    if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) {
        impl_->pi = PROCESS_INFORMATION{};
        throw std::runtime_error("cannot start " + (argv.empty() ? std::string() : argv[0]) + " (error " +
                                 std::to_string(gle) + ")");
    }
    impl_->outThread = std::thread(&Impl::pump, impl_->outRead, &impl_->out);
    impl_->errThread = std::thread(&Impl::pump, impl_->errRead, &impl_->err);
}

Child::~Child() = default;

unsigned long Child::pid() const { return impl_->pi.dwProcessId; }

StartTime Child::startTime() const { return creationTimeOf(impl_->pi.hProcess); }

bool Child::wait(double seconds) {
    const DWORD ms = seconds <= 0 ? 0 : static_cast<DWORD>(seconds * 1000.0);
    return WaitForSingleObject(impl_->pi.hProcess, ms) == WAIT_OBJECT_0;
}

void Child::kill() {
    TerminateProcess(impl_->pi.hProcess, 1);
    WaitForSingleObject(impl_->pi.hProcess, INFINITE);
}

long long Child::exitCode() const {
    DWORD code = 0;
    GetExitCodeProcess(impl_->pi.hProcess, &code);
    return static_cast<long long>(code);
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
    SOCKET sock = INVALID_SOCKET;
    int port = 0;
    std::atomic<int> attempts{0};
    std::atomic<bool> stop{false};
    std::vector<SOCKET> held;  // used by the thread, and by the destructor after it has ended
    std::thread th;
};

ProxySink::ProxySink(bool hold) : impl_(std::make_unique<Impl>()) {
    impl_->sock = loopbackSocket();
    sockaddr_in a = loopbackAddr(0);
    if (bind(impl_->sock, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(impl_->sock, 16) != 0) {
        closesocket(impl_->sock);
        throw Unavailable("cannot listen on loopback");
    }
    int len = sizeof a;
    getsockname(impl_->sock, reinterpret_cast<sockaddr*>(&a), &len);
    impl_->port = ntohs(a.sin_port);
    Impl* p = impl_.get();
    impl_->th = std::thread([p, hold] {
        while (!p->stop) {
            fd_set rd;
            FD_ZERO(&rd);
            FD_SET(p->sock, &rd);
            timeval tv{0, 100000};
            if (select(0, &rd, nullptr, nullptr, &tv) <= 0) continue;
            SOCKET c = accept(p->sock, nullptr, nullptr);
            if (c == INVALID_SOCKET) continue;
            ++p->attempts;
            if (hold) p->held.push_back(c);
            else closesocket(c);
        }
    });
}

ProxySink::~ProxySink() {
    impl_->stop = true;
    if (impl_->th.joinable()) impl_->th.join();
    for (const SOCKET c : impl_->held) closesocket(c);
    closesocket(impl_->sock);
}

int ProxySink::port() const { return impl_->port; }
int ProxySink::attempts() const { return impl_->attempts; }

// ---- environment and helpers ---------------------------------------------------------------------------------------
Env currentEnvironment() {
    Env env;
    wchar_t* block = GetEnvironmentStringsW();
    if (!block) return env;
    for (const wchar_t* p = block; *p; p += wcslen(p) + 1) {
        const std::size_t len = wcslen(p);
        if (p[0] == L'=') continue;  // per-drive current folders ("=C:"), not part of os.environ
        const std::string entry = narrow(p, len);
        const auto eq = entry.find('=');
        if (eq == std::string::npos) continue;
        std::string key = entry.substr(0, eq);
        for (char& c : key)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        bool replaced = false;
        for (auto& kv : env)
            if (kv.first == key) {
                kv.second = entry.substr(eq + 1);
                replaced = true;
            }
        if (!replaced) env.emplace_back(key, entry.substr(eq + 1));
    }
    FreeEnvironmentStringsW(block);
    return env;
}

std::string selfPath() {
    std::wstring buf(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
    return narrow(buf.data(), n);
}

char pathSeparator() { return ';'; }

int childSeeded() {
    SOCKET s = loopbackSocket();
    sockaddr_in a = loopbackAddr(0);
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(s, 1) != 0) return 1;
    int len = sizeof a;
    getsockname(s, reinterpret_cast<sockaddr*>(&a), &len);
    SOCKET c = loopbackSocket();
    if (connect(c, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return 1;
    SOCKET acc = accept(s, nullptr, nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    closesocket(c);
    if (acc != INVALID_SOCKET) closesocket(acc);
    closesocket(s);
    return 0;
}

bool connectOnce(int p, double timeoutSeconds) {
    SOCKET c = loopbackSocket();
    sockaddr_in a = loopbackAddr(p);
    if (connect(c, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) {
        closesocket(c);
        return false;
    }
    const DWORD ms = static_cast<DWORD>(timeoutSeconds * 1000.0);
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&ms), sizeof ms);
    char b;
    recv(c, &b, 1, 0);  // the sink closes at once; a reset or a timeout ends the read as well
    closesocket(c);
    return true;
}

bool connectHold(int p, double seconds) {
    SOCKET c = loopbackSocket();
    sockaddr_in a = loopbackAddr(p);
    const bool connected = connect(c, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0;
    if (connected) std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0)));
    closesocket(c);
    return connected;
}

int childBound(double seconds) {
    const auto s = loopbackSocket();
    sockaddr_in a = loopbackAddr(0);
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return 1;
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0)));
    closesocket(s);
    return 0;
}

}  // namespace mg::repo_check::offline
