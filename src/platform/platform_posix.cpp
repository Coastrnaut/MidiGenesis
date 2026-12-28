// Platform seam, POSIX implementation (MG-986). Compiled when not WIN32 (src/CMakeLists.txt). Linux x64 is the
// second platform (owner amendment 2026-12-06); it runs on dev fixtures only, the run of record stays on Windows.
#include "midigenesis/core/platform.h"
#include "midigenesis/core/checked_replace.h"
#include "midigenesis/core/fs.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <iterator>
#include <thread>
#include <vector>

#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>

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
#if defined(__linux__)
#include <linux/fs.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#endif
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace mg::platform {

Status checkedReplace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                      const std::function<void()>& check) {
    if (check) check();
    return replaceFile(tmp, target);
}

std::filesystem::path heldFile(const std::filesystem::path&) { return {}; }  // an open file stops nothing here (MG-5245)

// A rename replaces read-only and open files here; only a folder stays in the way.
Status checkReplaceable(const std::filesystem::path& target) {
    std::error_code ec;
    return std::filesystem::is_directory(target, ec) ? Status::fail("io.rename", "it is a folder") : okStatus();
}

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

namespace {
// MG-4721 FR-015: the entries directly in `folder`, or false when one is not a regular file or the folder cannot be read.
bool regularFilesIn(const std::filesystem::path& folder, std::vector<std::filesystem::path>& files, std::string& reason) {
    std::error_code ec;
    std::filesystem::directory_iterator it(folder, ec);
    for (; !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        std::error_code sec;
        const auto st = std::filesystem::symlink_status(it->path(), sec);
        if (sec || !std::filesystem::is_regular_file(st)) {
            reason = "it holds '" + mg::pathToUtf8(it->path().filename()) + "', which is not a plain file";
            return false;
        }
        files.push_back(it->path());
    }
    if (ec) {
        reason = "it cannot be read: " + ec.message();
        return false;
    }
    std::sort(files.begin(), files.end());
    return true;
}
std::vector<std::string> fileNames(const std::vector<std::filesystem::path>& files) {
    std::vector<std::string> names;
    for (const auto& f : files) names.push_back(mg::pathToUtf8(f.filename()));
    return names;
}
}  // namespace

namespace {
// MG-4721 FR-015: true when `p` (not followed) carries the immutable or append-only flag, or the flags cannot be read.
bool lockedFlag(const std::filesystem::path& p, std::string& why) {
#if defined(__APPLE__)
    struct stat st {};
    if (::lstat(p.c_str(), &st) != 0) {
        why = "its flags cannot be read";
        return true;
    }
    if (st.st_flags & (UF_IMMUTABLE | SF_IMMUTABLE | UF_APPEND | SF_APPEND)) {
        why = "it is locked (immutable or append-only)";
        return true;
    }
    return false;
#elif defined(__linux__)
    const int fd = ::open(p.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        why = "it cannot be opened to read its attributes";
        return true;
    }
    long flags = 0;
    const int rc = ::ioctl(fd, FS_IOC_GETFLAGS, &flags);
    const int err = errno;
    ::close(fd);
    if (rc != 0) {
        if (err == ENOTTY || err == EOPNOTSUPP || err == ENOSYS || err == EINVAL) return false;  // no such attributes here
        why = "its attributes cannot be read";
        return true;
    }
    if (flags & (FS_IMMUTABLE_FL | FS_APPEND_FL)) {
        why = "it is immutable or append-only";
        return true;
    }
    return false;
#else
    (void)p;
    (void)why;
    return false;
#endif
}
}  // namespace

// MG-4721 FR-015 (research R11): check every flag first; then unlink in name order, stopping at the first failure.
FolderRemoval removeFolderWhole(const std::filesystem::path& given) {
    // Mac run at 723199c306 (FR-012): a trailing separator is cut first, so "link/" is refused like "link" and never followed.
    std::filesystem::path folder = given;
    while (!folder.has_filename() && folder.has_relative_path() && folder.parent_path() != folder) folder = folder.parent_path();
    FolderRemoval r;
    // Outside reading finding 2 (FR-012): a folder that is itself a symbolic link is never followed. The files are removed
    // through a handle on the folder that was checked (unlinkat), so a folder swapped in meanwhile is never touched.
    struct stat ls {};
    if (::lstat(folder.c_str(), &ls) != 0 || !S_ISDIR(ls.st_mode)) {
        r.reason = S_ISLNK(ls.st_mode) ? "it is a symbolic link, which is never followed" : "it cannot be read";
        return r;
    }
    const int dfd = ::open(folder.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    struct stat fst {};
    if (dfd < 0 || ::fstat(dfd, &fst) != 0 || fst.st_dev != ls.st_dev || fst.st_ino != ls.st_ino) {
        if (dfd >= 0) ::close(dfd);
        r.reason = "it changed while it was checked, or it is a symbolic link";
        return r;
    }
    struct Held {
        int fd;
        ~Held() { ::close(fd); }
    } held{dfd};
    std::vector<std::filesystem::path> files;
    if (!regularFilesIn(folder, files, r.reason)) {
        r.kept = fileNames(files);
        return r;
    }
    std::string why;
    if (::access(folder.c_str(), W_OK | X_OK) != 0) r.reason = "the folder may not be changed";
    else if (lockedFlag(folder, why)) r.reason = "the folder: " + why;
    else
        for (const auto& f : files)
            if (lockedFlag(f, why)) {
                r.reason = "'" + mg::pathToUtf8(f.filename()) + "': " + why;
                break;
            }
    if (!r.reason.empty()) {
        r.kept = fileNames(files);
        return r;
    }
    std::size_t i = 0;
    for (; i < files.size(); ++i) {
        if (::unlinkat(dfd, files[i].filename().c_str(), 0) != 0) {
            r.reason = "'" + mg::pathToUtf8(files[i].filename()) + "' cannot be removed: " + std::strerror(errno);
            break;
        }
        r.removed.push_back(mg::pathToUtf8(files[i].filename()));
    }
    for (std::size_t k = i; k < files.size(); ++k) r.kept.push_back(mg::pathToUtf8(files[k].filename()));
    if (r.kept.empty()) {
        if (::rmdir(folder.c_str()) == 0) r.folderGone = true;
        else r.reason = std::strerror(errno);
    }
    return r;
}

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
    std::string file;
};

NamedProcessLock::NamedProcessLock(std::string name) : name_(std::move(name)), impl_(std::make_unique<Impl>()) {}

NamedProcessLock::~NamedProcessLock() {
    if (impl_->fd >= 0) {
        // The holder removes the file while it still holds the lock, so no empty lock file is left behind (a lock named
        // after a folder, such as the bundle swap lock, would otherwise leave one file per folder). A process that
        // opened the old file and waits on it sees, once it gets the lock, that the path no longer names that file and
        // opens the path again (acquire below), so two holders never exist.
        ::unlink(impl_->file.c_str());
        ::flock(impl_->fd, LOCK_UN);
        ::close(impl_->fd);
    }
}

bool NamedProcessLock::acquire(bool wait) {
    // flock on a per-user temp file: released by the kernel when the holder ends, so a dead holder never blocks (the
    // same effect as an abandoned Windows mutex). The file holds no data; the holder removes it when it releases.
    if (impl_->fd >= 0) return true;
    createFailed_ = true;  // until the lock file is open
    std::error_code ec;
    const std::filesystem::path dir = std::filesystem::temp_directory_path(ec);
    if (ec) return false;
    const std::string file = (dir / ("midigenesis-" + name_ + ".lock")).string();
    // Each retry follows a holder that released (and removed the file) while this process waited, so the loop ends;
    // it is still bounded, and a run of such releases longer than the bound reports the lock as busy.
    for (int attempt = 0; attempt < 100; ++attempt) {
        createFailed_ = true;  // until this open succeeds
        const int fd = ::open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (fd < 0) return false;
        createFailed_ = false;
        int rc;
        do {
            rc = ::flock(fd, LOCK_EX | (wait ? 0 : LOCK_NB));
        } while (rc != 0 && errno == EINTR);
        if (rc != 0) {
            ::close(fd);
            return false;
        }
        // The lock counts only when the path still names the locked file: a holder that released meanwhile removed it.
        // Retry only when the path is gone (ENOENT) or names another file; any other failure is reported as "cannot
        // create" (createFailed_), never retried.
        struct stat locked {};
        struct stat named {};
        if (::fstat(fd, &locked) != 0) {
            ::close(fd);
            createFailed_ = true;
            return false;
        }
        if (::stat(file.c_str(), &named) != 0) {
            const int err = errno;
            ::close(fd);
            if (err == ENOENT) continue;  // removed by its last holder: open the path again
            createFailed_ = true;
            return false;
        }
        if (locked.st_dev == named.st_dev && locked.st_ino == named.st_ino) {
            impl_->fd = fd;
            impl_->file = file;
            return true;
        }
        ::close(fd);  // the path names a newer file: open it again
    }
    return false;  // the lock changed hands more than the bound allows: busy
}

bool NamedProcessLock::held() const {
    return impl_->fd >= 0;
}

// ---- atomic save (MG-1025) ---------------------------------------------------------------------------------------
namespace detail {

// MG-3838 (platform.cpp): durable flush counts and the plant switch.
void noteFlush(int kind);
bool plainFlushOnly();

// MG-3838: one durable flush of an open file or folder. macOS: fsync only hands the bytes to the drive, which may keep them
// in its own cache; F_FULLFSYNC asks it to write that cache to the media. When F_FULLFSYNC is refused (some file systems
// do not support it) fsync runs instead and its result counts. Linux: fsync, as before.
int durableSync(int fd) {
#if defined(__APPLE__)
    if (!plainFlushOnly()) {
        noteFlush(0);
        if (::fcntl(fd, F_FULLFSYNC) == 0) return 0;
        noteFlush(1);
    }
#endif
    noteFlush(2);
    return ::fsync(fd);
}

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
    if (failAt == SaveStep::Flush || durableSync(fd) != 0) {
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

int appendFileDurably(const std::filesystem::path& path, std::string_view bytes, AppendFault failAt, bool flush, std::string& sys) {
    int err = 0;
    const auto lastError = [&sys, &err]() {
        err = errno;
        sys = std::generic_category().message(err);
    };
    if (failAt == AppendFault::Open) return 1;
    // A durable append uses O_DSYNC: each write returns once its bytes are on the device (no separate fsync).
    const int fd = ::open(path.c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC | (flush ? O_DSYNC : 0), 0666);
    if (fd < 0) {
        lastError();
        return 1;
    }
    if (failAt == AppendFault::DiskFull || failAt == AppendFault::Write) {
        ::close(fd);
        return failAt == AppendFault::DiskFull ? 4 : 2;
    }
    const std::size_t limit = failAt == AppendFault::ShortWrite ? bytes.size() / 2 : bytes.size();
    std::size_t done = 0;
    while (done < limit) {
        const ssize_t n = ::write(fd, bytes.data() + done, limit - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) {
            lastError();
            ::close(fd);
            return err == ENOSPC ? 4 : 2;
        }
        done += static_cast<std::size_t>(n);
    }
    if (failAt == AppendFault::ShortWrite) {
        ::fsync(fd);
        ::close(fd);
        return 2;
    }
    if (failAt == AppendFault::Flush) {  // test fault: the bytes are written, the flush is reported failed
        ::close(fd);
        return 3;
    }
    if (::close(fd) != 0) {
        lastError();
        return 3;
    }
    return 0;
}

int flushFileDurably(const std::filesystem::path& path, std::string& sys) {
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0 || durableSync(fd) != 0) {
        sys = std::generic_category().message(errno);
        if (fd >= 0) ::close(fd);
        return 3;
    }
    if (::close(fd) != 0) {
        sys = std::generic_category().message(errno);
        return 3;
    }
    return 0;
}

int flushNaming(const std::filesystem::path& target, std::string& sys) {
    const std::filesystem::path dir = target.parent_path().empty() ? std::filesystem::path(".") : target.parent_path();
    int rc = 0;
    const int fd = ::open(dir.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        do {
            rc = durableSync(fd);
        } while (rc != 0 && errno == EINTR);
    }
    const int e = fd < 0 || rc != 0 ? errno : 0;
    if (fd >= 0) ::close(fd);
    if (e == 0 || (fd >= 0 && folderFlushUnsupported(e))) return 0;
    sys = std::generic_category().message(e);
    return 2;
}

enum class Standing { Missing, Refused, Free, Held };  // as in platform.cpp; nobody asks here
Standing standingOf(const std::filesystem::path&) { return Standing::Free; }

int replaceDurably(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys) {
    if (std::rename(tmp.c_str(), target.c_str()) != 0) {
        sys = std::generic_category().message(errno);
        return 1;
    }
    return flushNaming(target, sys);
}

int renameExclusive(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys) {
#if defined(__APPLE__)
    if (::renamex_np(tmp.c_str(), target.c_str(), RENAME_EXCL) == 0) return 0;
#elif defined(SYS_renameat2)
    constexpr unsigned kNoReplace = 1;  // RENAME_NOREPLACE; older C libraries have neither the name nor the function
    if (::syscall(SYS_renameat2, AT_FDCWD, tmp.c_str(), AT_FDCWD, target.c_str(), kNoReplace) == 0) return 0;
#else
    errno = ENOSYS;
#endif
    const int e = errno;
    if (e == EEXIST) return 1;
    sys = std::generic_category().message(e);
    return e == ENOSYS || e == EINVAL || e == ENOTSUP ? 2 : 3;
}

}  // namespace detail

// ---- bounded child run (MG-1027) -----------------------------------------------------------------------------------
namespace {

constexpr std::size_t kRunBlock = 64 * 1024;

struct BoundedSink {
    int fd = -1;
    std::size_t limit = 0;
    std::string kept;
    bool discarded = false;

    // Reads what is available (the fd is non-blocking); false at end of stream or on an error.
    bool drain(std::string& block) {
        for (;;) {
            const ssize_t got = ::read(fd, block.data(), block.size());
            if (got > 0) {
                const std::size_t n = static_cast<std::size_t>(got);
                const std::size_t room = limit > kept.size() ? limit - kept.size() : 0;
                const std::size_t take = n < room ? n : room;
                kept.append(block.data(), take);
                if (take < n) discarded = true;
                continue;
            }
            if (got < 0 && errno == EINTR) continue;
            if (got < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return true;
            return false;
        }
    }
};

void closeFd(int& fd) {
    if (fd >= 0) {
        ::close(fd);
        fd = -1;
    }
}

bool cloexecPipe(int fds[2]) {
    if (::pipe(fds) != 0) return false;
    ::fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    ::fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    return true;
}

std::string secondsText(double s) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", s);
    return buf;
}

// Writes `text` to `fd` and closes it. SIGPIPE is blocked on this thread only, so a child that stops reading gives
// EPIPE here instead of ending the caller; the pending signal is then taken back.
void writeStdin(int fd, std::string text) {
    sigset_t pipeSet, old;
    sigemptyset(&pipeSet);
    sigaddset(&pipeSet, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &pipeSet, &old);
    std::size_t done = 0;
    bool broken = false;
    while (done < text.size()) {
        const ssize_t n = ::write(fd, text.data() + done, std::min(text.size() - done, kRunBlock));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) {
            broken = errno == EPIPE;
            break;
        }
        done += static_cast<std::size_t>(n);
    }
    ::close(fd);
    if (broken) {  // sigwait returns at once when SIGPIPE is pending (sigtimedwait is missing on macOS)
        sigset_t pending;
        sigemptyset(&pending);
        if (sigpending(&pending) == 0 && sigismember(&pending, SIGPIPE) == 1) {
            int sig = 0;
            sigwait(&pipeSet, &sig);
        }
    }
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
}

#if !defined(__APPLE__)
// MG-1151 T023: the start gate of a run with onStarted. posix_spawn has no suspended start here, so the child is forked
// and waits for one byte on the gate pipe before it sets up its streams and executes the program; between fork and exec
// it makes system calls only. The PID and the start time do not change at the exec. When the caller ends before the
// byte is written the child reads end of file and ends without running the program. A failed step (dup2, chdir, exec)
// sends its errno on the status pipe, which closes by itself when the exec succeeds.
struct GatedChild {
    pid_t pid = -1;
    int gate[2] = {-1, -1};    // the parent keeps the read end too, so writing to a killed child raises no SIGPIPE
    int status[2] = {-1, -1};
    void closeAllEnds() {
        for (int* p : {gate, status}) {
            closeFd(p[0]);
            closeFd(p[1]);
        }
    }
};

// 0, or the errno of the step that failed (no child then).
int startGated(GatedChild& c, const char* program, char* const* argv, char* const* envp, const char* cwd, int in, int out,
               int err) {
    if (!cloexecPipe(c.gate) || !cloexecPipe(c.status)) {
        const int e = errno;
        c.closeAllEnds();
        return e;
    }
    c.pid = ::fork();
    if (c.pid < 0) {
        const int e = errno;
        c.closeAllEnds();
        return e;
    }
    if (c.pid == 0) {
        ::setpgid(0, 0);
        ::close(c.gate[1]);
        char go = 0;
        ssize_t n;
        do {
            n = ::read(c.gate[0], &go, 1);
        } while (n < 0 && errno == EINTR);
        if (n != 1) ::_exit(127);
        if (::dup2(in, 0) >= 0 && ::dup2(out, 1) >= 0 && ::dup2(err, 2) >= 0 && (!cwd || ::chdir(cwd) == 0))
            ::execvpe(program, argv, envp);
        const int e = errno;
        const ssize_t sent = ::write(c.status[1], &e, sizeof e);
        ::_exit(sent == static_cast<ssize_t>(sizeof e) ? 127 : 126);
    }
    ::setpgid(c.pid, c.pid);  // also here, so the group exists before the callback runs
    closeFd(c.status[1]);
    return 0;
}

// Lets the child go and waits until its exec has happened or failed. 0, the errno of the failed step, or kStartUnknown
// when that cannot be told (gatedStartResult); on both failures the child is ended and reaped.
int releaseGated(GatedChild& c) {
    const char go = 1;
    ssize_t n;
    do {
        n = ::write(c.gate[1], &go, 1);
    } while (n < 0 && errno == EINTR);
    const bool released = n == 1;  // otherwise the child ends without an exec and without a record
    closeFd(c.gate[1]);
    int childError = 0;
    do {
        n = ::read(c.status[0], &childError, sizeof childError);
    } while (n < 0 && errno == EINTR);
    c.closeAllEnds();
    const int result = released ? gatedStartResult(n, childError) : kStartUnknown;
    if (result == 0) return 0;
    ::kill(-c.pid, SIGKILL);  // the child leads its own group; after a read error the program may be running
    int status = 0;
    while (::waitpid(c.pid, &status, 0) < 0 && errno == EINTR) {
    }
    return result;
}
#endif

}  // namespace

BoundedResult runBounded(const std::string& program, const std::vector<std::string>& args,
                         const BoundedOptions& options) {
    BoundedResult r;
    if (options.stdinText && options.stdinFile) {
        r.message = "cannot start " + program + ": both a standard input text and a standard input file were given";
        return r;
    }
    int out[2] = {-1, -1}, err[2] = {-1, -1}, in[2] = {-1, -1};
    auto closeAll = [&] {
        for (int* p : {out, err, in}) {
            closeFd(p[0]);
            closeFd(p[1]);
        }
    };
    if (!cloexecPipe(out) || !cloexecPipe(err)) {
        r.message = "cannot start " + program + ": cannot create pipes (" + std::strerror(errno) + ")";
        closeAll();
        return r;
    }
    if (options.stdinFile) {
        in[0] = ::open(options.stdinFile->c_str(), O_RDONLY | O_CLOEXEC);
        if (in[0] < 0) {
            r.message = "cannot open the stdin file";
            closeAll();
            return r;
        }
    } else if (!cloexecPipe(in)) {
        r.message = "cannot start " + program + ": cannot create pipes (" + std::strerror(errno) + ")";
        closeAll();
        return r;
    }

    // Environment: inherited, with `env` entries added or replacing a same-name entry.
    std::vector<std::string> envStore;
    for (char** e = environ; e && *e; ++e) {
        const std::string entry(*e);
        bool replaced = false;
        for (const auto& [k, v] : options.env)
            if (entry.compare(0, k.size() + 1, k + "=") == 0) replaced = true;
        if (!replaced) envStore.push_back(entry);
    }
    for (const auto& [k, v] : options.env) envStore.push_back(k + "=" + v);
    std::vector<char*> envp;
    for (auto& e : envStore) envp.push_back(e.data());
    envp.push_back(nullptr);
    std::vector<std::string> argStore;
    argStore.push_back(program);
    argStore.insert(argStore.end(), args.begin(), args.end());
    std::vector<char*> argv;
    for (auto& a : argStore) argv.push_back(a.data());
    argv.push_back(nullptr);

    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, in[0], 0);
    posix_spawn_file_actions_adddup2(&fa, out[1], 1);
    posix_spawn_file_actions_adddup2(&fa, err[1], 2);
    std::string cwd;
    if (options.cwd) {
        cwd = options.cwd->string();
#if defined(__APPLE__)
        posix_spawn_file_actions_addchdir(&fa, cwd.c_str());
#else
        posix_spawn_file_actions_addchdir_np(&fa, cwd.c_str());
#endif
    }
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    const bool gated = static_cast<bool>(options.onStarted);  // MG-1151: the child waits until the callback has returned
#if defined(__APPLE__)
    // The child is created stopped, before its first instruction, and SIGCONT below lets it go.
    posix_spawnattr_setflags(&attr, static_cast<short>(POSIX_SPAWN_SETPGROUP | (gated ? POSIX_SPAWN_START_SUSPENDED : 0)));
#else
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP);
#endif
    posix_spawnattr_setpgroup(&attr, 0);
    pid_t pid = -1;
    int rc = 0;
#if defined(__APPLE__)
    rc = posix_spawnp(&pid, program.c_str(), &fa, &attr, argv.data(), envp.data());
#else
    GatedChild gate;
    if (gated) {
        rc = startGated(gate, program.c_str(), argv.data(), envp.data(), options.cwd ? cwd.c_str() : nullptr, in[0], out[1], err[1]);
        pid = gate.pid;
    } else {
        rc = posix_spawnp(&pid, program.c_str(), &fa, &attr, argv.data(), envp.data());
    }
#endif
    posix_spawn_file_actions_destroy(&fa);
    posix_spawnattr_destroy(&attr);
    closeFd(in[0]);
    closeFd(out[1]);
    closeFd(err[1]);
    if (rc == 0 && gated) {
        try {
            options.onStarted(static_cast<long long>(pid), processStartTime(pid).value_or(std::string()));
        } catch (...) {  // the child has run nothing: end it, so it does not wait forever
            ::kill(pid, SIGKILL);
            int ended = 0;
            while (::waitpid(pid, &ended, 0) < 0 && errno == EINTR) {
            }
#if !defined(__APPLE__)
            gate.closeAllEnds();
#endif
            closeAll();
            throw;
        }
#if defined(__APPLE__)
        ::kill(pid, SIGCONT);
#else
        rc = releaseGated(gate);
#endif
    }
    if (rc != 0) {
        r.message = "cannot start " + program +
                    (rc == kStartUnknown ? std::string(" (the reason is not known)")
                                         : " (error " + std::to_string(rc) + ": " + std::strerror(rc) + ")");
        closeAll();
        return r;
    }

    std::thread writer;
    if (in[1] >= 0) {
        const int w = in[1];
        in[1] = -1;
        try {
            writer = std::thread(writeStdin, w, options.stdinText.value_or(std::string()));
        } catch (...) {
            ::close(w);  // the child sees end of input
        }
    }
    BoundedSink sinks[2];
    sinks[0].fd = out[0];
    sinks[0].limit = options.maxOut;
    sinks[1].fd = err[0];
    sinks[1].limit = options.maxErr;
    for (auto& s : sinks) ::fcntl(s.fd, F_SETFL, ::fcntl(s.fd, F_GETFL) | O_NONBLOCK);
    bool live[2] = {true, true};
    std::string block(kRunBlock, '\0');

    const double limitS = options.timeoutSeconds < 0 ? 0.0 : options.timeoutSeconds;
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(static_cast<long long>(limitS * 1000.0));
    bool exited = false, timedOut = false;
    // Polls both streams until the child has exited (seen without reaping it, so its group id stays reserved) and
    // both streams have ended, or the deadline passes.
    while (true) {
        if (!exited) {
            siginfo_t info{};
            info.si_pid = 0;
            if (waitid(P_PID, static_cast<id_t>(pid), &info, WEXITED | WNOHANG | WNOWAIT) == 0 && info.si_pid == pid)
                exited = true;
        }
        if (exited && !live[0] && !live[1]) break;
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        if (left.count() <= 0) {
            timedOut = !exited;
            break;
        }
        pollfd fds[2];
        nfds_t n = 0;
        int which[2];
        for (int i = 0; i < 2; ++i)
            if (live[i]) {
                fds[n] = pollfd{sinks[i].fd, POLLIN, 0};
                which[n++] = i;
            }
        const int wait = static_cast<int>(std::min<long long>(left.count(), 50));
        if (n == 0) {
            // MAC-TT-3: both streams have ended and only the exit is awaited, which usually follows within a few ms;
            // checking every 1 ms instead of sleeping up to 50 ms saves about 50 ms per short child.
            ::poll(nullptr, 0, std::min(wait, 1));
            continue;
        }
        if (::poll(fds, n, wait) <= 0) continue;
        for (nfds_t k = 0; k < n; ++k)
            if (fds[k].revents != 0 && !sinks[which[k]].drain(block)) live[which[k]] = false;
    }
    // Every process left in the group is stopped now: on timeout the child itself, after an exit the leftovers.
    ::kill(-pid, SIGKILL);
    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    // Leftovers were in the group and are gone; read what they wrote before the stop (bounded by a grace period).
    const auto grace = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while ((live[0] || live[1]) && std::chrono::steady_clock::now() < grace) {
        pollfd fds[2];
        nfds_t n = 0;
        int which[2];
        for (int i = 0; i < 2; ++i)
            if (live[i]) {
                fds[n] = pollfd{sinks[i].fd, POLLIN, 0};
                which[n++] = i;
            }
        if (::poll(fds, n, 50) <= 0) continue;
        for (nfds_t k = 0; k < n; ++k)
            if (fds[k].revents != 0 && !sinks[which[k]].drain(block)) live[which[k]] = false;
    }
    if (writer.joinable()) writer.join();
    closeAll();

    r.out = std::move(sinks[0].kept);
    r.err = std::move(sinks[1].kept);
    r.truncated = sinks[0].discarded || sinks[1].discarded;
    if (timedOut) {
        r.kind = RunKind::Timeout;
        r.message = program + " did not finish within " + secondsText(limitS) + " seconds; its process group was stopped";
        return r;
    }
    if (WIFEXITED(status)) r.exitCode = WEXITSTATUS(status);
    else if (WIFSIGNALED(status)) r.exitCode = -WTERMSIG(status);
    if (r.truncated) {
        r.kind = RunKind::OutputCap;
        r.message = program + " wrote more than the output limit; the excess was discarded";
        return r;
    }
    r.kind = RunKind::Exited;
    return r;
}


// MG-1151: stops the process only when its live start time equals the recorded one (processStartTime in host_info_*).
// The check and the signal are two steps; the window between them is a few microseconds and the start time makes a
// reused PID visible before it.
StopOutcome stopRecordedProcess(long long pid, const std::string& startTime) {
    if (pid <= 0) return StopOutcome::not_alive;
    const auto live = processStartTime(pid);
    if (!live) return ::kill(static_cast<pid_t>(pid), 0) == 0 ? StopOutcome::failed : StopOutcome::not_alive;
    if (*live != startTime) return StopOutcome::pid_reused;
    if (::kill(static_cast<pid_t>(pid), SIGKILL) != 0) return errno == ESRCH ? StopOutcome::not_alive : StopOutcome::failed;
    for (int i = 0; i < 500 && processStartTime(pid); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return StopOutcome::stopped;
}

// MG-4848: the stop key. The handler does only what a signal handler may do.
static const int kKeySignals[] = {SIGINT, SIGHUP, SIGTERM, SIGALRM, SIGPIPE};
static struct sigaction oldKey[std::size(kKeySignals)];

static void onKeySignal(int signal) {
    const int kept = errno;
    // Of `... | tee log`, tee ends at the first Ctrl+C. The next line that this program prints must not end it.
    if (signal == SIGPIPE) return;
    if (signal == SIGALRM) StopKey::timeIsUp();
    else StopKey::pressed(signal == SIGINT ? StopKey::Press::Key : StopKey::Press::Close);
    errno = kept;
}

void StopKey::listen(bool on) {
    if (!on) ::alarm(0);
    for (std::size_t i = 0; i < std::size(kKeySignals); ++i) {
        if (!on) {
            ::sigaction(kKeySignals[i], &oldKey[i], nullptr);
            continue;
        }
        struct sigaction act;
        std::memset(&act, 0, sizeof act);
        act.sa_handler = onKeySignal;
        act.sa_flags = SA_RESTART;
        sigemptyset(&act.sa_mask);  // no "::": a macro on macOS
        ::sigaction(kKeySignals[i], nullptr, &oldKey[i]);
        // nohup: a hang-up that is ignored stays ignored
        if (kKeySignals[i] == SIGALRM || oldKey[i].sa_handler != SIG_IGN) ::sigaction(kKeySignals[i], &act, nullptr);
    }
}

void StopKey::say(const char* text, std::size_t size) {
    if (::write(STDERR_FILENO, text, size) < 0) return;  // nobody is left to read it
}

void StopKey::quitLater() { ::alarm(8); }
void StopKey::quit() {
    for (const auto& g : groups_)
        if (const auto pid = static_cast<pid_t>(g.load()); pid > 0) {
            ::kill(-pid, SIGKILL);
            ::kill(pid, SIGKILL);  // it may not have made its group yet
        }
    ::_exit(5);
}

}  // namespace mg::platform
