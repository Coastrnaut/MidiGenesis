// Platform seam, POSIX implementation (MG-986). Compiled when not WIN32 (src/CMakeLists.txt). Linux x64 is the
// second platform (owner amendment 2026-12-06); it runs on dev fixtures only, the run of record stays on Windows.
#include "midigenesis/core/platform.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <sys/file.h>
#if defined(__GLIBC__)
#include <gnu/libc-version.h>
#endif
#if defined(__APPLE__)
#include <sys/sysctl.h>
#endif
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

namespace mg::platform {

std::optional<std::string> getEnv(std::string_view name) {
    const std::string n(name);
    const char* v = std::getenv(n.c_str());
    if (!v) return std::nullopt;
    return std::string(v);
}

bool setEnv(std::string_view name, std::string_view value) {
    return ::setenv(std::string(name).c_str(), std::string(value).c_str(), 1) == 0;
}

bool unsetEnv(std::string_view name) {
    return ::unsetenv(std::string(name).c_str()) == 0;
}

void suppressErrorDialogs() {}

std::string mathRuntime() {
#if defined(__GLIBC__)
    return std::string("glibc ") + gnu_get_libc_version();
#elif defined(__APPLE__)
    // Chore C48-2: libm is part of libSystem and has no version of its own, so the macOS product version names it (the
    // runtime pin set key; scripts/experiments/evidence.py math_runtime() reads the same sysctl).
    char version[64] = {};
    std::size_t size = sizeof version - 1;
    if (sysctlbyname("kern.osproductversion", version, &size, nullptr, 0) == 0 && version[0] != 0)
        return std::string("libsystem_m macOS ") + version;
    return "libsystem_m unknown";
#else
    return "libc unknown";
#endif
}

bool errorDialogsSuppressed() {
    return true;
}

std::tm utcCalendar(std::time_t t) {
    std::tm tm{};
    gmtime_r(&t, &tm);
    return tm;
}

bool isLinkOrReparsePoint(const std::filesystem::file_status& status) { return std::filesystem::is_symlink(status); }

std::filesystem::path noFollowTempDirectory(std::error_code& ec) {
    std::filesystem::path tmp = std::filesystem::temp_directory_path(ec);
    if (!ec) tmp = std::filesystem::canonical(tmp, ec);
    return tmp;
}

CpuTimes processCpuTimes() {
    CpuTimes t;
    struct rusage ru {};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        auto toSec = [](const struct timeval& v) { return static_cast<double>(v.tv_sec) + static_cast<double>(v.tv_usec) * 1e-6; };
        t.userSeconds = toSec(ru.ru_utime);
        t.kernelSeconds = toSec(ru.ru_stime);
        t.source = "getrusage";
        return t;
    }
    t.source = "getrusage failed";
    return t;
}

std::optional<std::string> quoteArgument(std::string_view a) {
    std::string q = "'";
    for (char c : a) {
        if (c == '\0' || c == '\r' || c == '\n') return std::nullopt;
        if (c == '\'') q += "'\\''";
        else q.push_back(c);
    }
    q.push_back('\'');
    return q;
}

PipeResult runShellPipe(const std::string& commandLine) {
    PipeResult res;
    std::FILE* p = popen(commandLine.c_str(), "r");
    if (!p) return res;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) res.out.append(buf, n);
    const int st = pclose(p);
    res.exitCode = (st != -1 && WIFEXITED(st)) ? WEXITSTATUS(st) : -1;
    return res;
}

// ---- process end, physical memory and the named lock (chore C47a) ---------------------------------------------------

[[noreturn]] void terminateNow(int code) {
    // A kill, not an exit: no stdio flush, no atexit handler, no destructor (as TerminateProcess on Windows).
    ::_exit(code);
}

std::optional<std::int64_t> physicalMemoryBytes() {
    const long pages = ::sysconf(_SC_PHYS_PAGES);
    const long pageSize = ::sysconf(_SC_PAGESIZE);
    if (pages <= 0 || pageSize <= 0) return std::nullopt;
    return static_cast<std::int64_t>(pages) * static_cast<std::int64_t>(pageSize);
}

std::vector<std::filesystem::path> restoreSqliteSidecarWriteAccess(const std::filesystem::path& database) {
    // Chore F6-3: only sidecars this user may change (chmod fails otherwise) and only when the database itself is
    // writable again; the bits copied are the database's, exactly what SQLite gives a sidecar it creates now.
    std::vector<std::filesystem::path> changed;
    struct stat db {};
    if (::stat(database.c_str(), &db) != 0 || !S_ISREG(db.st_mode) || ::access(database.c_str(), W_OK) != 0) return changed;
    for (const char* suffix : {"-wal", "-shm"}) {
        std::filesystem::path side = database;
        side += suffix;
        struct stat st {};
        if (::lstat(side.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
        if (::access(side.c_str(), W_OK) == 0) continue;
        if (::chmod(side.c_str(), db.st_mode & 07777) == 0) changed.push_back(side);
    }
    return changed;
}

namespace {
struct StackCall {
    void (*fn)(void*);
    void* context;
};
void* runStackCall(void* arg) {
    auto* call = static_cast<StackCall*>(arg);
    call->fn(call->context);
    return nullptr;
}
}  // namespace

bool runWithStack(std::size_t stackBytes, void (*fn)(void*), void* context) {
    // Chore F6-1: libstdc++/libc++ std::regex recurses once per matched character; the caller sizes the stack from the
    // input length. The stack is reserved address space (mmap), committed only as the recursion touches it.
    const long page = ::sysconf(_SC_PAGESIZE);
    const std::size_t pageSize = page > 0 ? static_cast<std::size_t>(page) : 4096;
    std::size_t size = stackBytes < static_cast<std::size_t>(PTHREAD_STACK_MIN) ? static_cast<std::size_t>(PTHREAD_STACK_MIN) : stackBytes;
    size = (size + pageSize - 1) / pageSize * pageSize;
    pthread_attr_t attr;
    if (::pthread_attr_init(&attr) != 0) return false;
    StackCall call{fn, context};
    pthread_t thread;
    const bool started = ::pthread_attr_setstacksize(&attr, size) == 0 && ::pthread_create(&thread, &attr, &runStackCall, &call) == 0;
    ::pthread_attr_destroy(&attr);
    if (!started) return false;
    return ::pthread_join(thread, nullptr) == 0;
}

struct NamedProcessLock::Impl {
    int fd = -1;
};

NamedProcessLock::NamedProcessLock(std::string name) : name_(std::move(name)), impl_(std::make_unique<Impl>()) {}

NamedProcessLock::~NamedProcessLock() {
    if (impl_->fd >= 0) {
        ::flock(impl_->fd, LOCK_UN);
        ::close(impl_->fd);
    }
}

bool NamedProcessLock::acquire(bool wait) {
    // flock on a per-user temp file: released by the kernel when the holder ends, so a dead holder never blocks (the
    // same effect as an abandoned Windows mutex). The file itself stays; it holds no data.
    if (impl_->fd >= 0) return true;
    std::error_code ec;
    const std::filesystem::path dir = std::filesystem::temp_directory_path(ec);
    if (ec) return false;
    const std::string file = (dir / ("midigenesis-" + name_ + ".lock")).string();
    const int fd = ::open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0) return false;
    int rc;
    do {
        rc = ::flock(fd, LOCK_EX | (wait ? 0 : LOCK_NB));
    } while (rc != 0 && errno == EINTR);
    if (rc != 0) {
        ::close(fd);
        return false;
    }
    impl_->fd = fd;
    return true;
}

bool NamedProcessLock::held() const {
    return impl_->fd >= 0;
}

// ---- atomic save (MG-1025) ---------------------------------------------------------------------------------------
namespace detail {

unsigned long currentProcessId() { return static_cast<unsigned long>(getpid()); }

int writeNewFileDurably(const std::filesystem::path& tmp, std::string_view bytes, SaveStep failAt, std::string& sys) {
    const auto lastError = [&sys]() { sys = std::generic_category().message(errno); };
    if (failAt == SaveStep::Create) return 1;
    const int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
    if (fd < 0) {
        lastError();
        return 1;
    }
    std::size_t done = 0;
    while (done < bytes.size() && failAt != SaveStep::Write) {
        const ssize_t n = ::write(fd, bytes.data() + done, bytes.size() - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) {
            lastError();
            ::close(fd);
            return 2;
        }
        done += static_cast<std::size_t>(n);
    }
    if (failAt == SaveStep::Write) {
        ::close(fd);
        return 2;
    }
    if (failAt == SaveStep::Flush || ::fsync(fd) != 0) {
        if (failAt != SaveStep::Flush) lastError();
        ::close(fd);
        return 3;
    }
    if (::close(fd) != 0) {
        lastError();
        return 3;
    }
    return 0;
}

int replaceDurably(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys) {
    if (std::rename(tmp.c_str(), target.c_str()) != 0) {
        sys = std::generic_category().message(errno);
        return 1;
    }
    const std::filesystem::path dir = target.parent_path().empty() ? std::filesystem::path(".") : target.parent_path();
    const int fd = ::open(dir.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0 || ::fsync(fd) != 0) {
        sys = std::generic_category().message(errno);
        if (fd >= 0) ::close(fd);
        return 2;
    }
    ::close(fd);
    return 0;
}

}  // namespace detail

}  // namespace mg::platform
