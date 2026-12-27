// The named process lock off Windows (MG-986, MG-5233).
#include "midigenesis/core/platform.h"
#include "named_lock_posix.h"

#include <cerrno>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace mg::platform {

namespace detail {
std::string lockFolder() {
    std::error_code ec;
    return std::filesystem::temp_directory_path(ec).string();
}
bool makeLockFolder(const std::string&) { return true; }
}  // namespace detail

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

}  // namespace mg::platform
