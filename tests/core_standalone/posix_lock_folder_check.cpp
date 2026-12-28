// MG-5233 core.posix_lock_folder (macOS, Linux): the named process lock lies in one folder per user, whatever TMPDIR says, and a
// program from before MG-5233, which locks a file in its temporary folder, and a new one keep each other out.
// Usage: posix_lock_folder_check                                  (the test)
//        posix_lock_folder_check --try|--try-unset|--try-no-files|--wait|--die <name>   (child: 0 got it, 3 taken, 4 could not be made)
//        posix_lock_folder_check --count <name> <file> <times>    (child: adds to the number in the file under the lock)
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../../src/platform/named_lock_posix.h"
#include "mg_temp_dir.h"
#include "midigenesis/core/platform.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;
using platform::NamedProcessLock;
using platform::detail::lockFolder;
using platform::detail::makeLockFolder;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
void part(const char* name) {
    std::printf("part: %s\n", name);
    std::fflush(stdout);
}
void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

int child(const std::string& mode, int argc, char** argv) {
    if (mode == "--try-unset") platform::unsetEnv("TMPDIR");
    if (mode == "--try-no-files") {  // no further file can be opened
        struct rlimit none {};
        if (::getrlimit(RLIMIT_NOFILE, &none) != 0) return 6;
        none.rlim_cur = 3;
        if (::setrlimit(RLIMIT_NOFILE, &none) != 0) return 6;
    }
    NamedProcessLock lock(argv[2]);
    if (mode == "--count") {
        for (int i = 0; argc >= 5 && i < std::atoi(argv[4]); ++i) {
            NamedProcessLock each(argv[2]);
            if (!each.acquire(true)) return each.createFailed() ? 4 : 3;
            int n = 0;
            std::ifstream(argv[3]) >> n;
            sleepMs(1);
            std::ofstream(argv[3]) << n + 1;
        }
        return 0;
    }
    if (!lock.acquire(mode == "--wait")) return lock.createFailed() ? 4 : 3;
    if (mode == "--die") ::_exit(0);  // a hard end: nothing is released or removed
    return 0;
}

std::string self;
int start(const std::string& mode, const std::string& name, const fs::path& temp, const std::vector<std::string>& more = {}) {
    std::vector<std::string> args = {"posix_lock_folder_check", mode, name};
    args.insert(args.end(), more.begin(), more.end());
    platform::CommandOptions o;
    o.environment = {{"TMPDIR", temp.string()}};
    return platform::runCommand(self, args, o).exitCode;
}

// A program from before MG-5233: a locked file in its temporary folder, removed at the release.
class OldProgram {
public:
    OldProgram(const fs::path& temp, const std::string& name) : file_((temp / ("midigenesis-" + name + ".lock")).string()) {
        fd_ = ::open(file_.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        got_ = fd_ >= 0 && ::flock(fd_, LOCK_EX | LOCK_NB) == 0;
    }
    ~OldProgram() { release(); }
    OldProgram(const OldProgram&) = delete;
    OldProgram& operator=(const OldProgram&) = delete;
    bool got() const { return got_; }
    void release() {
        if (fd_ < 0) return;
        if (got_) ::unlink(file_.c_str());
        ::close(fd_);
        fd_ = -1;
    }

private:
    std::string file_;
    int fd_ = -1;
    bool got_ = false;
};
}  // namespace

MG_TEST_MAIN_ARGS(posix_lock_folder_check, int argc, char** argv) {
    if (argc >= 3) return child(argv[1], argc, argv);
    self = argv[0];
    mgtest::ScopedTempDir tmp("mg5233_");
    const fs::path a = tmp.path() / "a", b = tmp.path() / "b";
    fs::create_directories(a);
    fs::create_directories(b);
    check(platform::setEnv("TMPDIR", a.string()), "TMPDIR is set");
    int number = 0;
    const auto next = [&] { return "mg5233-" + std::to_string(::getpid()) + "-" + std::to_string(++number); };
    const auto fileIn = [](const fs::path& folder, const std::string& name) { return folder / ("midigenesis-" + name + ".lock"); };

    part("one folder, whatever the surroundings say");
    const std::string folder = lockFolder();
    check(!folder.empty() && folder.front() == '/', "the folder has a full path");
    {
        const auto home = platform::getEnv("HOME");
        for (const char* v : {"TMPDIR", "HOME", "XDG_RUNTIME_DIR", "TMP", "TEMP"}) platform::setEnv(v, b.string());
        check(lockFolder() == folder, "another TMPDIR, HOME or XDG_RUNTIME_DIR changes nothing");
        for (const char* v : {"XDG_RUNTIME_DIR", "TMP", "TEMP"}) platform::unsetEnv(v);
        if (home) platform::setEnv("HOME", *home);
        platform::setEnv("TMPDIR", a.string());
        check(folder.rfind(tmp.path().string(), 0) != 0, "the folder doesn't lie in the temporary folder");
    }

    part("other TMPDIR");
    int kept = 0, freed = 0;
    for (int i = 0; i < 100; ++i) {
        const std::string name = next();
        {
            NamedProcessLock lock(name);
            check(lock.acquire(false) && lock.held() && !lock.createFailed(), "the first program gets the lock");
            kept += start("--try", name, b) == 3;
        }
        if (i % 10 == 0) freed += start("--try", name, b) == 0;
    }
    check(kept == 100, "a second program with another TMPDIR is kept out: " + std::to_string(kept) + " of 100");
    check(freed == 10, "it gets the lock after the release: " + std::to_string(freed) + " of 10");
    {
        const std::string name = next();
        NamedProcessLock lock(name);
        check(lock.acquire(false), "held");
        check(start("--try-unset", name, b) == 3, "kept out without TMPDIR");
        check(start("--try", name, tmp.path() / "missing") == 3, "kept out with a TMPDIR that doesn't exist");
    }
    check(start("--try-unset", next(), b) == 0, "gets a free lock without TMPDIR");

    part("end of the holder");
    {
        const std::string name = next();
        check(start("--die", name, b) == 0, "a program ends while it holds the lock");
        NamedProcessLock lock(name);
        check(lock.acquire(false), "the lock is free at once");
    }

    part("five programs count");
    {
        const std::string name = next(), file = (tmp.path() / "count.txt").string();
        std::ofstream(file) << 0;
        std::vector<std::future<int>> all;
        for (int i = 0; i < 5; ++i) {
            const fs::path own = tmp.path() / ("count" + std::to_string(i));
            fs::create_directories(own);
            all.push_back(std::async(std::launch::async, [=] { return start("--count", name, own, {file, "40"}); }));
        }
        for (auto& f : all) {
            const int code = f.get();
            check(code == 0, "a counting program got the lock each time: exit code " + std::to_string(code));
        }
        int n = 0;
        std::ifstream(file) >> n;
        check(n == 200, "the count is 200: " + std::to_string(n));
    }

    part("older program");
    {
        const std::string name = next();
        OldProgram old(b, name);
        check(old.got() && start("--try", name, b) == 3, "an older program keeps a new one out");
        auto waiting = std::async(std::launch::async, [&] { return start("--wait", name, b); });
        check(waiting.wait_for(std::chrono::milliseconds(500)) == std::future_status::timeout, "the new one waits");
        old.release();
        check(waiting.wait_for(std::chrono::seconds(30)) == std::future_status::ready && waiting.get() == 0, "and gets the lock then");
        NamedProcessLock lock(name);
        check(lock.acquire(false), "held by the new one");
        for (int i = 0; i < 20; ++i) check(!OldProgram(a, name).got(), "a new program keeps an older one out in every try");
    }

    part("nothing stays held");
    {
        const std::string name = next();
        OldProgram old(a, name);
        NamedProcessLock lock(name);
        check(!lock.acquire(false) && !lock.held() && !lock.createFailed(), "taken, not: could not be made");
        for (int i = 0; i < 20; ++i) check(start("--try", name, a) == 3, "an older program keeps a new one out in every try");
        check(start("--try", name, b) == 0, "the lock folder's file is free again");
        old.release();
        check(lock.acquire(false) && lock.held(), "the same object gets it later");
    }

    part("no file is left");
    {
        const std::string name = next();
        {
            NamedProcessLock lock(name);
            check(lock.acquire(false) && fs::exists(fileIn(folder, name)) && fs::exists(fileIn(a, name)), "both files are there while it is held");
        }
        check(!fs::exists(fileIn(folder, name)) && !fs::exists(fileIn(a, name)), "none is there afterwards");
    }

    part("old place not usable");
    {
        const fs::path closed = tmp.path() / "closed";
        fs::create_directories(closed);
        fs::permissions(closed, fs::perms::owner_read | fs::perms::owner_exec);
        const std::string name = next();
        check(start("--try", name, closed) == 0, "a temporary folder without the right to write stops nothing");
        NamedProcessLock lock(name);
        check(lock.acquire(false) && start("--try", name, closed) == 3, "the lock holds there, too");
        fs::permissions(closed, fs::perms::owner_all);
        const std::string same = next();
        check(start("--try", same, folder) == 0, "the temporary folder may be the lock folder itself");
    }

    part("untrusted folder");
    {
        const fs::path good = tmp.path() / "good", file = tmp.path() / "file", link = tmp.path() / "link", open = tmp.path() / "open";
        check(makeLockFolder(good.string()) && makeLockFolder(good.string()), "made when missing, and used again");
        struct stat s {};
        check(::stat(good.c_str(), &s) == 0 && (s.st_mode & 07777) == 0700, "for the user alone");
        fs::create_directory_symlink(good, link);
        std::ofstream(file) << "x";
        check(!makeLockFolder(link.string()), "not a link, even to a good folder");
        check(!makeLockFolder(file.string()), "not a file");
        check(!makeLockFolder((tmp.path() / "no" / "folder").string()) && !makeLockFolder(""), "not without the folder above it");
        for (const ::mode_t mode : {0701, 0710, 0720, 0755, 0777}) {
            fs::create_directory(open);
            ::chmod(open.c_str(), mode);
            check(!makeLockFolder(open.string()), "not open to others: " + std::to_string(mode));
            fs::remove(open);
        }
        for (const char* foreign : {"/root", "/private/var/audit", "/private/var/backups"}) {  // the administrator's
            struct stat f {};
            if (::geteuid() == 0 || ::lstat(foreign, &f) != 0 || f.st_uid == ::geteuid()) continue;
            check(!makeLockFolder(foreign), std::string("not another user's folder: ") + foreign);
        }

        // The same through the lock itself: it can't be made, nobody holds it, and nothing is written anywhere. In each of these
        // folders a file could be made, so only the check keeps the lock out. The folder /tmp belongs to the administrator.
        // A file and a missing folder above are left to makeLockFolder: there no lock file could be made without the check either.
        fs::create_directory(open);
        ::chmod(open.c_str(), 0755);
        for (const fs::path& bad : {link, open, fs::canonical("/tmp")}) {
            if (bad.filename() == "tmp" && ::geteuid() == 0) continue;
            const std::string name = next();
            platform::detail::useLockFolderForTest(bad.string());
            for (const bool wait : {false, true}) {
                NamedProcessLock lock(name);
                check(!lock.acquire(wait) && !lock.held() && lock.createFailed(), "no lock in " + bad.filename().string());
                check(!fs::exists(fileIn(bad, name)) && !fs::exists(fileIn(a, name)), "and no file there or in the old place");
            }
            platform::detail::useLockFolderForTest("");
            NamedProcessLock lock(name);
            check(lock.acquire(false), "the lock is free in the right folder");
        }
        check(fs::is_empty(good) && fs::is_empty(open), "nothing was written into the folders");
        platform::detail::useLockFolderForTest(good.string());
        {
            const std::string name = next();
            NamedProcessLock lock(name);
            check(lock.acquire(false) && fs::exists(fileIn(good, name)), "a good folder in the same way is used");
        }
        const fs::path fresh = tmp.path() / "fresh";
        platform::detail::useLockFolderForTest(fresh.string());
        {
            NamedProcessLock lock(next());
            struct stat f {};
            check(lock.acquire(false) && ::lstat(fresh.c_str(), &f) == 0 && (f.st_mode & 07777) == 0700, "acquire makes a missing folder");
        }
        platform::detail::useLockFolderForTest("");

        int made = 0;
        for (int i = 0; i < 20; ++i) {
            const std::string at = (tmp.path() / ("race" + std::to_string(i))).string();
            auto x = std::async(std::launch::async, [&] { return makeLockFolder(at); });
            auto y = std::async(std::launch::async, [&] { return makeLockFolder(at); });
            const bool first = x.get(), second = y.get();
            made += first && second;
        }
        check(made == 20, "two makers at once are both served: " + std::to_string(made) + " of 20");
    }

    part("errors of the system");
    for (const int skip : {0, 1}) {  // 0: the file in the lock folder, 1: the one in the old place
        const std::string where = skip == 0 ? " (lock folder)" : " (old place)";
        for (const bool wait : {false, true}) {
            const std::string name = next();
            NamedProcessLock lock(name);
            platform::detail::failLockCallForTest(ENOLCK, skip);
            check(!lock.acquire(wait) && !lock.held() && lock.createFailed(), "no locks left: could not be made, not taken" + where);
            check(start("--try", name, a) == 0, "nothing stays held after it" + where);
            platform::detail::failOpenForTest(EMFILE, skip);
            check(!lock.acquire(wait) && !lock.held() && lock.createFailed(), "no files left: could not be made" + where);
            check(start("--try", name, a) == 0, "nothing stays held after that" + where);
            platform::detail::failLockCallForTest(EINTR, skip);
            platform::detail::failOpenForTest(EINTR, skip);
            check(lock.acquire(wait) && lock.held() && !lock.createFailed(), "an interrupted call is made again" + where);
        }
    }
    check(start("--try-no-files", next(), b) == 4, "a program that can't open another file: could not be made");

    if (failures == 0) std::printf("posix_lock_folder_check: OK\n");
    return failures == 0 ? 0 : 1;
}
