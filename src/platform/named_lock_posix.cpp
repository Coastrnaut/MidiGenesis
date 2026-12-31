// The named process lock off Windows (MG-986, MG-5233): a locked file in one folder per user. The folder doesn't depend on the
// environment, so two programs with different TMPDIR values meet. Until no program from before MG-5233 is in use, the lock is
// also held in the old place, the temporary folder of this program, where such a program looks for it.
#include "midigenesis/core/platform.h"
#include "named_lock_posix.h"

#include <cerrno>
#include <chrono>
#include <climits>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace mg::platform {

namespace detail {

static std::string testFolder;
void useLockFolderForTest(const std::string& folder) { testFolder = folder; }

struct TestFault {
    int error = 0;
    int skip = 0;
    bool hit() {  // sets errno, once
        if (error == 0 || skip-- > 0) return false;
        errno = std::exchange(error, 0);
        return true;
    }
};
static TestFault testLock, testOpen;
void failLockCallForTest(int error, int skip) { testLock = {error, skip}; }
void failOpenForTest(int error, int skip) { testOpen = {error, skip}; }

std::string lockFolder() {
    if (!testFolder.empty()) return testFolder;
#if defined(__APPLE__)
    char path[PATH_MAX];
    const std::size_t size = ::confstr(_CS_DARWIN_USER_DIR, path, sizeof path);  // this user's own folder; never cleaned by age
    if (size == 0 || size > sizeof path) return {};
    return (std::filesystem::path(path) / "midigenesis-locks").string();
#else
    return "/tmp/midigenesis-locks-" + std::to_string(::geteuid());
#endif
}

bool makeLockFolder(const std::string& folder) {
    if (::mkdir(folder.c_str(), 0700) != 0 && errno != EEXIST) return false;
    struct stat s {};
    return ::lstat(folder.c_str(), &s) == 0 && S_ISDIR(s.st_mode) && s.st_uid == ::geteuid() && (s.st_mode & 077) == 0;
}

}  // namespace detail

namespace {

// One lock file. Released by the kernel when the holder ends, so a dead holder never blocks. The file holds no data.
struct LockFile {
    int fd = -1;
    std::string path;

    enum class Take { Got, Taken, NoAccess, Failed };  // NoAccess: no program of this user can lock a file there

    Take take(const std::string& file, bool wait) {
        // Each retry follows a holder that released (and removed the file) in between, so somebody gets on each time. A program
        // that waits goes on until it has the lock: with a bound of 100 it gave up now and then when five programs took turns.
        // A program that doesn't wait stops after 100.
        for (int attempt = 0; wait || attempt < 100; ++attempt) {
            int f;
            do {
                f = detail::testOpen.hit() ? -1 : ::open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
            } while (f < 0 && errno == EINTR);
            if (f < 0) {
                const int e = errno;
                const bool none = e == ENOENT || e == ENOTDIR || e == EACCES || e == EPERM || e == EROFS || e == ELOOP;
                return none ? Take::NoAccess : Take::Failed;
            }
            int rc;
            do {
                rc = detail::testLock.hit() ? -1 : ::flock(f, LOCK_EX | (wait ? 0 : LOCK_NB));
            } while (rc != 0 && errno == EINTR);
            if (rc != 0) {
                const bool taken = errno == EWOULDBLOCK;  // any other error, such as no locks left, says nothing about a holder
                ::close(f);
                return taken ? Take::Taken : Take::Failed;
            }
            // The lock counts only when the path still names the locked file: a holder that released meanwhile removed it.
            // Retry only when the path is gone (ENOENT) or names another file.
            struct stat locked {};
            struct stat named {};
            if (::fstat(f, &locked) != 0) {
                ::close(f);
                return Take::Failed;
            }
            if (::stat(file.c_str(), &named) != 0) {
                const int e = errno;
                ::close(f);
                if (e == ENOENT) continue;
                return Take::Failed;
            }
            if (locked.st_dev == named.st_dev && locked.st_ino == named.st_ino) {
                fd = f;
                path = file;
                return Take::Got;
            }
            ::close(f);
        }
        return Take::Taken;
    }

    // The holder removes the file while it still holds the lock, so no empty lock file is left behind. A process that opened
    // the old file and waits on it sees, once it gets the lock, that the path no longer names that file and opens it again.
    void release() {
        if (fd < 0) return;
        ::unlink(path.c_str());
        ::flock(fd, LOCK_UN);
        ::close(fd);
        fd = -1;
    }
};

}  // namespace

struct NamedProcessLock::Impl {
    LockFile own;  // in the lock folder: decides between programs from MG-5233 on
    LockFile old;  // in the old place: keeps an older program out, and is kept out by it
};

NamedProcessLock::NamedProcessLock(std::string name) : name_(std::move(name)), impl_(std::make_unique<Impl>()) {}

NamedProcessLock::~NamedProcessLock() {
    impl_->old.release();
    impl_->own.release();
}

bool NamedProcessLock::acquire(bool wait) {
    if (held()) return true;
    createFailed_ = true;
    const std::string folder = detail::lockFolder();
    if (folder.empty() || !detail::makeLockFolder(folder)) return false;  // never another folder: two programs could miss each other
    const std::string file = "/midigenesis-" + name_ + ".lock";
    const auto own = impl_->own.take(folder + file, wait);
    createFailed_ = own == LockFile::Take::NoAccess || own == LockFile::Take::Failed;
    if (own != LockFile::Take::Got) return false;

    // Always in this order. An older program takes only the second file, so nobody waits in a circle.
    std::error_code ec;
    const std::filesystem::path temp = std::filesystem::temp_directory_path(ec);
    if (ec) return true;  // an older program can't lock anything there either
    if (std::filesystem::equivalent(temp, folder, ec)) return true;
    const auto old = impl_->old.take(temp.string() + file, wait);
    if (old == LockFile::Take::Got || old == LockFile::Take::NoAccess) return true;
    createFailed_ = old == LockFile::Take::Failed;
    impl_->own.release();
    return false;
}

bool NamedProcessLock::acquireWithin(std::chrono::milliseconds limit) {
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!acquire(false)) {
        if (createFailed() || std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

bool NamedProcessLock::held() const {
    return impl_->own.fd >= 0;
}

}  // namespace mg::platform
