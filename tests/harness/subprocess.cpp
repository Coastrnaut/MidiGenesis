// MG-966: see subprocess.h.
#include "subprocess.h"

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <spawn.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace mgh {

namespace {

// One pipe's received bytes, filled by a reader thread.
struct Stream {
    std::mutex m;
    std::condition_variable cv;
    std::string data;
    bool eof = false;

    void append(const char* p, std::size_t n) {
        {
            std::lock_guard<std::mutex> lock(m);
            data.append(p, n);
        }
        cv.notify_all();
    }
    void close() {
        {
            std::lock_guard<std::mutex> lock(m);
            eof = true;
        }
        cv.notify_all();
    }
    std::string take() {
        std::lock_guard<std::mutex> lock(m);
        std::string out;
        out.swap(data);
        return out;
    }
};

std::chrono::milliseconds toMs(double seconds) {
    if (seconds < 0) {
        seconds = 0;
    }
    return std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0));
}

}  // namespace

struct Session::Impl {
    Stream out;
    Stream err;
    std::thread outReader;
    std::thread errReader;
    bool started = false;
    bool exited = false;
    bool timedOut = false;
    int exitCode = -1;
    double cpuSeconds = -1.0;
#ifdef _WIN32
    HANDLE process = nullptr;
    HANDLE job = nullptr;
    HANDLE stdinWrite = nullptr;
#else
    pid_t pid = -1;
    int stdinWrite = -1;
#endif

    void joinReaders() {
        if (outReader.joinable()) {
            outReader.join();
        }
        if (errReader.joinable()) {
            errReader.join();
        }
    }
};

namespace {

#ifdef _WIN32

std::wstring widen(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

// Quoting by the MSVC command-line rules (CommandLineToArgvW / the CRT).
void appendQuoted(std::wstring& cmd, const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        cmd += arg;
        return;
    }
    cmd.push_back(L'"');
    for (std::size_t i = 0;; ++i) {
        std::size_t backslashes = 0;
        while (i < arg.size() && arg[i] == L'\\') {
            ++i;
            ++backslashes;
        }
        if (i == arg.size()) {
            cmd.append(backslashes * 2, L'\\');
            break;
        }
        if (arg[i] == L'"') {
            cmd.append(backslashes * 2 + 1, L'\\');
        } else {
            cmd.append(backslashes, L'\\');
        }
        cmd.push_back(arg[i]);
    }
    cmd.push_back(L'"');
}

std::wstring upper(const std::wstring& s) {
    std::wstring u = s;
    for (auto& c : u) {
        if (c >= L'a' && c <= L'z') {
            c = static_cast<wchar_t>(c - L'a' + L'A');
        }
    }
    return u;
}

// Inherited environment with spec.env entries replacing same-name entries (case-insensitive, as Windows does).
std::wstring environmentBlock(const std::vector<std::pair<std::string, std::string>>& extra) {
    std::vector<std::wstring> entries;
    if (wchar_t* base = GetEnvironmentStringsW()) {
        for (const wchar_t* p = base; *p != L'\0';) {
            std::wstring e(p);
            p += e.size() + 1;
            entries.push_back(std::move(e));
        }
        FreeEnvironmentStringsW(base);
    }
    for (const auto& [k, v] : extra) {
        const std::wstring key = upper(widen(k)) + L"=";
        std::vector<std::wstring> kept;
        for (auto& e : entries) {
            if (upper(e.substr(0, key.size())) != key) {
                kept.push_back(std::move(e));
            }
        }
        kept.push_back(widen(k) + L"=" + widen(v));
        entries.swap(kept);
    }
    std::wstring block;
    for (const auto& e : entries) {
        block += e;
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    return block;
}

void readLoop(HANDLE h, Stream* s) {
    char buf[4096];
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(h, buf, sizeof buf, &got, nullptr) || got == 0) {
            break;
        }
        s->append(buf, got);
    }
    CloseHandle(h);
    s->close();
}

bool start(Session::Impl& im, const RunSpec& spec) {
    SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE outR = nullptr, outW = nullptr, errR = nullptr, errW = nullptr, inR = nullptr, inW = nullptr;
    if (!CreatePipe(&outR, &outW, &sa, 0) || !CreatePipe(&errR, &errW, &sa, 0) || !CreatePipe(&inR, &inW, &sa, 0)) {
        for (HANDLE h : {outR, outW, errR, errW, inR, inW}) {
            if (h) {
                CloseHandle(h);
            }
        }
        return false;
    }
    SetHandleInformation(outR, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(errR, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(inW, HANDLE_FLAG_INHERIT, 0);

    // Only this child's three pipe ends are inherited, so concurrent sessions never keep each other's pipes open.
    HANDLE inherit[3] = {inR, outW, errW};
    SIZE_T attrSize = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attrSize);
    std::vector<unsigned char> attrBuf(attrSize);
    auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrBuf.data());
    InitializeProcThreadAttributeList(attrs, 1, 0, &attrSize);
    UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof inherit, nullptr, nullptr);

    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = inR;
    si.StartupInfo.hStdOutput = outW;
    si.StartupInfo.hStdError = errW;
    si.lpAttributeList = attrs;

    std::wstring cmd;
    appendQuoted(cmd, widen(spec.program));
    for (const auto& a : spec.args) {
        cmd.push_back(L' ');
        appendQuoted(cmd, widen(a));
    }
    std::wstring env;
    if (!spec.env.empty()) {
        env = environmentBlock(spec.env);
    }
    const std::wstring cwd = widen(spec.workingDir);
    std::wstring app = widen(spec.program);
    // As CreateProcess does for a searched name, a path without an extension that names no file gets ".exe".
    if (GetFileAttributesW(app.c_str()) == INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW((app + L".exe").c_str()) != INVALID_FILE_ATTRIBUTES) {
        app += L".exe";
    }

    PROCESS_INFORMATION pi{};
    const DWORD flags = CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW;
    // A bare program name is searched on PATH; a path is used as given.
    const bool bare = spec.program.find_first_of("/\\") == std::string::npos;
    const BOOL ok = CreateProcessW(bare ? nullptr : app.c_str(), cmd.data(), nullptr, nullptr, TRUE, flags,
                                   env.empty() ? nullptr : env.data(), cwd.empty() ? nullptr : cwd.c_str(),
                                   &si.StartupInfo, &pi);
    DeleteProcThreadAttributeList(attrs);
    CloseHandle(inR);
    CloseHandle(outW);
    CloseHandle(errW);
    if (!ok) {
        CloseHandle(outR);
        CloseHandle(errR);
        CloseHandle(inW);
        return false;
    }
    im.job = CreateJobObjectW(nullptr, nullptr);
    if (im.job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(im.job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
        AssignProcessToJobObject(im.job, pi.hProcess);
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    im.process = pi.hProcess;
    im.stdinWrite = inW;
    if (spec.closeStdout) {  // MG-1953: the child's writes to stdout now fail
        CloseHandle(outR);
        im.out.close();
    } else {
        im.outReader = std::thread(readLoop, outR, &im.out);
    }
    im.errReader = std::thread(readLoop, errR, &im.err);
    return true;
}

void killTree(Session::Impl& im) {
    if (im.job) {
        TerminateJobObject(im.job, 1);
    } else if (im.process) {
        TerminateProcess(im.process, 1);
    }
}

// Waits up to `ms`; true when the child exited (exit code stored).
bool waitExit(Session::Impl& im, std::chrono::milliseconds ms) {
    if (WaitForSingleObject(im.process, static_cast<DWORD>(ms.count())) != WAIT_OBJECT_0) {
        return false;
    }
    DWORD code = 0;
    GetExitCodeProcess(im.process, &code);
    im.exitCode = static_cast<int>(code);
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION acct{};
    if (im.job && QueryInformationJobObject(im.job, JobObjectBasicAccountingInformation, &acct, sizeof acct, nullptr))
        im.cpuSeconds = static_cast<double>(acct.TotalUserTime.QuadPart + acct.TotalKernelTime.QuadPart) * 1e-7;
    return true;
}

void closeStdinHandle(Session::Impl& im) {
    if (im.stdinWrite) {
        CloseHandle(im.stdinWrite);
        im.stdinWrite = nullptr;
    }
}

bool writeAll(Session::Impl& im, const std::string& bytes) {
    std::size_t done = 0;
    while (done < bytes.size()) {
        DWORD wrote = 0;
        if (!im.stdinWrite || !WriteFile(im.stdinWrite, bytes.data() + done, static_cast<DWORD>(bytes.size() - done),
                                         &wrote, nullptr)) {
            return false;
        }
        done += wrote;
    }
    return true;
}

void releaseHandles(Session::Impl& im) {
    if (im.process) {
        CloseHandle(im.process);
        im.process = nullptr;
    }
    if (im.job) {
        CloseHandle(im.job);
        im.job = nullptr;
    }
}

constexpr unsigned kStartFailureA = 0xC0000142u;
constexpr unsigned kStartFailureB = 0xC000012Du;

#else  // POSIX

void readLoop(int fd, Stream* s) {
    char buf[4096];
    for (;;) {
        const ssize_t got = ::read(fd, buf, sizeof buf);
        if (got < 0 && errno == EINTR) {
            continue;
        }
        if (got <= 0) {
            break;
        }
        s->append(buf, static_cast<std::size_t>(got));
    }
    ::close(fd);
    s->close();
}

bool makePipe(int fds[2]) {
    if (::pipe(fds) != 0) {
        return false;
    }
    ::fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    ::fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    return true;
}

bool start(Session::Impl& im, const RunSpec& spec) {
    static const bool ignoreSigpipe = [] {
        std::signal(SIGPIPE, SIG_IGN);
        return true;
    }();
    (void)ignoreSigpipe;
    int in[2], out[2], err[2];
    if (!makePipe(in)) {
        return false;
    }
    if (!makePipe(out)) {
        ::close(in[0]);
        ::close(in[1]);
        return false;
    }
    if (!makePipe(err)) {
        ::close(in[0]);
        ::close(in[1]);
        ::close(out[0]);
        ::close(out[1]);
        return false;
    }
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, in[0], 0);
    posix_spawn_file_actions_adddup2(&fa, out[1], 1);
    posix_spawn_file_actions_adddup2(&fa, err[1], 2);
#if defined(__APPLE__)
    // macOS 26 (the deployment target) has the POSIX 2024 name and deprecates the _np one (-Werror).
    if (!spec.workingDir.empty()) {
        posix_spawn_file_actions_addchdir(&fa, spec.workingDir.c_str());
    }
#elif defined(__GLIBC__)
    if (!spec.workingDir.empty()) {
        posix_spawn_file_actions_addchdir_np(&fa, spec.workingDir.c_str());
    }
#endif
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&attr, 0);

    std::vector<std::string> argStore;
    argStore.push_back(spec.program);
    argStore.insert(argStore.end(), spec.args.begin(), spec.args.end());
    std::vector<char*> argv;
    for (auto& a : argStore) {
        argv.push_back(a.data());
    }
    argv.push_back(nullptr);

    std::vector<std::string> envStore;
    for (char** e = environ; e && *e; ++e) {
        std::string entry(*e);
        bool replaced = false;
        for (const auto& kv : spec.env) {
            if (entry.compare(0, kv.first.size() + 1, kv.first + "=") == 0) {
                replaced = true;
            }
        }
        if (!replaced) {
            envStore.push_back(std::move(entry));
        }
    }
    for (const auto& kv : spec.env) {
        envStore.push_back(kv.first + "=" + kv.second);
    }
    std::vector<char*> envp;
    for (auto& e : envStore) {
        envp.push_back(e.data());
    }
    envp.push_back(nullptr);

    pid_t pid = -1;
    // A bare program name is searched on PATH, as CreateProcessW does above (MAC-TEST-040: posix_spawn alone takes a
    // path, so "git" was never found off Windows); a name with a slash is used as given.
    const bool bare = spec.program.find('/') == std::string::npos;
    const int rc = bare ? posix_spawnp(&pid, spec.program.c_str(), &fa, &attr, argv.data(), envp.data())
                        : posix_spawn(&pid, spec.program.c_str(), &fa, &attr, argv.data(), envp.data());
    posix_spawn_file_actions_destroy(&fa);
    posix_spawnattr_destroy(&attr);
    ::close(in[0]);
    ::close(out[1]);
    ::close(err[1]);
    if (rc != 0) {
        ::close(in[1]);
        ::close(out[0]);
        ::close(err[0]);
        return false;
    }
    im.pid = pid;
    im.stdinWrite = in[1];
    if (spec.closeStdout) {  // MG-1953: the child's writes to stdout now fail (EPIPE, or SIGPIPE if not ignored)
        ::close(out[0]);
        im.out.close();
    } else {
        im.outReader = std::thread(readLoop, out[0], &im.out);
    }
    im.errReader = std::thread(readLoop, err[0], &im.err);
    return true;
}

void killTree(Session::Impl& im) {
    if (im.pid > 0) {
        ::kill(-im.pid, SIGKILL);
        ::kill(im.pid, SIGKILL);
    }
}

bool waitExit(Session::Impl& im, std::chrono::milliseconds ms) {
    const auto deadline = std::chrono::steady_clock::now() + ms;
    for (;;) {
        int status = 0;
        struct rusage ru {};
        const pid_t r = ::wait4(im.pid, &status, WNOHANG, &ru);
        if (r == im.pid) {
            im.exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
            im.cpuSeconds = static_cast<double>(ru.ru_utime.tv_sec + ru.ru_stime.tv_sec) +
                            static_cast<double>(ru.ru_utime.tv_usec + ru.ru_stime.tv_usec) * 1e-6;
            return true;
        }
        if (r < 0 && errno != EINTR) {
            return true;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void closeStdinHandle(Session::Impl& im) {
    if (im.stdinWrite >= 0) {
        ::close(im.stdinWrite);
        im.stdinWrite = -1;
    }
}

bool writeAll(Session::Impl& im, const std::string& bytes) {
    std::size_t done = 0;
    while (done < bytes.size()) {
        if (im.stdinWrite < 0) {
            return false;
        }
        const ssize_t n = ::write(im.stdinWrite, bytes.data() + done, bytes.size() - done);
        if (n < 0 && errno == EINTR) {
            continue;
        }
        if (n <= 0) {
            return false;
        }
        done += static_cast<std::size_t>(n);
    }
    return true;
}

void releaseHandles(Session::Impl& /*im*/) {}

constexpr unsigned kStartFailureA = 0xFFFFFFFFu;  // no loader start failure code on POSIX
constexpr unsigned kStartFailureB = 0xFFFFFFFFu;

#endif

}  // namespace

Session::Session(const RunSpec& spec) : impl_(std::make_unique<Impl>()) {
    impl_->started = start(*impl_, spec);
    if (!impl_->started) {
        impl_->out.close();
        impl_->err.close();
        impl_->exited = true;
    }
}

Session::~Session() {
    if (impl_->started && !impl_->exited) {
        killTree(*impl_);
        waitExit(*impl_, std::chrono::milliseconds(10000));
        impl_->exited = true;
    }
    closeStdinHandle(*impl_);
    if (impl_->started) {
        killTree(*impl_);  // stray grandchildren holding the pipes
    }
    impl_->joinReaders();
    releaseHandles(*impl_);
}

bool Session::started() const { return impl_->started; }

bool Session::writeLine(const std::string& text) { return impl_->started && writeAll(*impl_, text + "\n"); }

bool Session::write(const std::string& bytes) { return impl_->started && writeAll(*impl_, bytes); }

std::optional<std::string> Session::readLine(double timeoutSeconds) {
    Stream& s = impl_->out;
    std::unique_lock<std::mutex> lock(s.m);
    const bool ready = s.cv.wait_for(lock, toMs(timeoutSeconds),
                                     [&] { return s.data.find('\n') != std::string::npos || s.eof; });
    if (!ready) {
        return std::nullopt;
    }
    const std::size_t nl = s.data.find('\n');
    std::string line;
    if (nl == std::string::npos) {
        if (s.data.empty()) {
            return std::nullopt;
        }
        line.swap(s.data);
    } else {
        line = s.data.substr(0, nl);
        s.data.erase(0, nl + 1);
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

void Session::closeStdin() { closeStdinHandle(*impl_); }

int Session::wait(double timeoutSeconds) {
    if (!impl_->started) {
        return -1;
    }
    if (!impl_->exited) {
        if (!waitExit(*impl_, toMs(timeoutSeconds))) {
            impl_->timedOut = true;
            killTree(*impl_);
            waitExit(*impl_, std::chrono::milliseconds(10000));
            impl_->exitCode = -1;
        }
        impl_->exited = true;
        closeStdinHandle(*impl_);
        killTree(*impl_);  // the child is gone; stop grandchildren that would keep the pipes open
        impl_->joinReaders();
    }
    return impl_->exitCode;
}

bool Session::timedOut() const { return impl_->timedOut; }

double Session::cpuSeconds() const { return impl_->cpuSeconds; }

std::string Session::stdoutRest() { return impl_->out.take(); }

std::string Session::stderrText() {
    std::lock_guard<std::mutex> lock(impl_->err.m);
    return impl_->err.data;
}

RunResult run(const RunSpec& spec) {
    RunResult r;
    for (int attempt = 1; attempt <= 3; ++attempt) {
        Session s(spec);
        r.starts = attempt;
        if (!s.started()) {
            r.startFailed = true;
            r.exitCode = -1;
            return r;
        }
        if (!spec.stdinText.empty()) {
            s.write(spec.stdinText);
        }
        s.closeStdin();
        r.exitCode = s.wait(spec.timeoutSeconds);
        r.timedOut = s.timedOut();
        r.cpuSeconds = s.cpuSeconds();
        r.out = s.stdoutRest();
        r.err = s.stderrText();
        const auto code = static_cast<unsigned>(r.exitCode);
        const bool loaderFailure = (code == kStartFailureA || code == kStartFailureB) && r.out.empty() && r.err.empty();
        if (r.timedOut || !loaderFailure) {
            return r;
        }
    }
    r.startFailed = true;
    return r;
}

}  // namespace mgh
