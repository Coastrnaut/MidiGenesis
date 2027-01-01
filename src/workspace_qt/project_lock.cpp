// MG-325: per-project lock (operating-system byte-range lock + holder description). See
// include/midigenesis/workspace_qt/project_lock.h and specs/325-mg-325-per-project-locking/contracts/project-lock.md.
// MG-990: one source, two lock implementations: Windows LockFileEx (unchanged) and POSIX open-file-description locks
// (F_OFD_SETLK, owned by each open of the file, so two opens in one process conflict as on Windows). The description
// format and every diagnosis sentence are shared.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#ifndef _GNU_SOURCE
#define _GNU_SOURCE  // F_OFD_SETLK
#endif
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "midigenesis/workspace_qt/project_lock.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>
#include <QTemporaryDir>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/ids.h"

namespace mg::ws {

struct ProjectLock::Handle {
    std::string found;  // MG-2278: the lock file's bytes before this session wrote its own description
#ifdef _WIN32
    HANDLE file = INVALID_HANDLE_VALUE;
#else
    int fd = -1;
#endif
};

namespace {

// The locked byte lies far beyond the description, so other processes can still read the description (S474: an
// exclusive range lock only denies access to that range; locking beyond end of file is allowed).
constexpr std::size_t kMaxDescriptionBytes = 4096;

std::string descriptionText(const LockHolder& self) {
    Json j = Json::object();
    j["schema"] = kLockSchema;
    j["pid"] = Json(static_cast<std::int64_t>(self.pid));
    j["app"] = self.app;
    j["appVersion"] = self.appVersion;
    j["startedAt"] = formatUtc(self.startedAt);
    j["session"] = self.session;
    j["state"] = self.released ? "released" : "held";
    return j.dump();
}

// nullopt + readable=true when empty; nullopt + readable=false when unparseable.
std::optional<LockHolder> parseDescription(const std::string& text, bool& readable) {
    readable = true;
    if (text.empty()) return std::nullopt;
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed->isObject() || parsed.value()["schema"].asString() != kLockSchema || !parsed.value()["pid"].isInt()) {
        readable = false;
        return std::nullopt;
    }
    const Json& j = parsed.value();
    LockHolder h;
    h.pid = static_cast<std::uint32_t>(j["pid"].asInt());
    h.app = j["app"].asString();
    h.appVersion = j["appVersion"].asString();
    auto t = parseUtc(j["startedAt"].asString());
    if (t.ok()) h.startedAt = t.value();
    h.session = j["session"].asString();
    h.released = j["state"].asString() == "released";
    return h;
}

std::string describe(const LockHolder& h) {
    return "process " + std::to_string(h.pid) + ", " + (h.app.empty() ? std::string("unknown app") : h.app) + " " + h.appVersion +
           ", started " + formatUtc(h.startedAt);
}

std::string newSession() {
    auto u = processIdGenerator().nextUuid();
    std::string s = u.ok() ? u->toString() : std::string(36, '0');
    std::string hex;
    for (char c : s)
        if (c != '-') hex += c;
    return hex;
}

// ---- diagnosis shared by both platforms (MG-990) ----
void diagnoseHeldByOther(LockAttempt& out, const std::optional<LockHolder>& described) {
    out.diagnosis.status = LockStatus::HeldByOther;
    out.diagnosis.message = described ? "The workspace is open in another MidiGenesis session (" + describe(*described) +
                                            "); it is opened read-only."
                                      : "The workspace is open in another session; it is opened read-only.";
}

void diagnoseAcquired(LockAttempt& out, bool readable, const std::optional<LockHolder>& described) {
    out.diagnosis.status = LockStatus::Acquired;
    if (!readable) {
        out.diagnosis.message = "The previous lock description was unreadable; this session now holds the workspace.";
    } else if (described && !described->released) {
        out.diagnosis.previousSessionCrashed = true;
        out.diagnosis.message = "The previous session (" + describe(*described) +
                                ") ended without closing the workspace; check for unsaved work before continuing.";
    } else if (described) {
        out.diagnosis.message = "The previous session closed the workspace normally.";
    } else {
        out.diagnosis.message = "This session holds the workspace.";
    }
}

LockHolder makeSelf(std::uint32_t pid, const std::string& appVersion) {
    LockHolder self;
    self.pid = pid;
    self.app = "MidiGenesis";
    self.appVersion = appVersion.substr(0, 32);
    self.startedAt = utcNow();
    self.session = newSession();
    return self;
}

void describeProbe(LockProbe& out) {
    if (out.held)
        out.message = out.holder ? "The workspace is open in another MidiGenesis session (" + describe(*out.holder) + ")."
                                 : "The workspace is open in another session.";
    else if (out.holder && !out.holder->released)
        out.message = "No session holds the workspace; the previous session (" + describe(*out.holder) + ") ended without closing it.";
    else
        out.message = "No session holds the workspace.";
}

#ifdef _WIN32
constexpr DWORD kLockOffsetHigh = 0x100;  // offset 2^40
constexpr DWORD kMaxDescription = static_cast<DWORD>(kMaxDescriptionBytes);

std::string lastErrorText(const char* what) { return std::string(what) + " (Windows error " + std::to_string(GetLastError()) + ")"; }

std::wstring lockPathOf(const std::string& dir) {
    return QDir(QString::fromUtf8(dir.c_str())).filePath(QString::fromLatin1(kLockFileName)).toStdWString();
}

Result<std::string> readDescription(HANDLE h) {
    LARGE_INTEGER zero{};
    if (!SetFilePointerEx(h, zero, nullptr, FILE_BEGIN)) return Result<std::string>::fail("ws.lock.io", lastErrorText("seek failed"));
    std::string buf(kMaxDescription, '\0');
    DWORD got = 0;
    if (!ReadFile(h, buf.data(), kMaxDescription, &got, nullptr)) return Result<std::string>::fail("ws.lock.io", lastErrorText("read failed"));
    buf.resize(got);
    return buf;
}

Status writeDescription(HANDLE h, const LockHolder& self) {
    const std::string text = descriptionText(self);
    LARGE_INTEGER zero{};
    DWORD written = 0;
    if (!SetFilePointerEx(h, zero, nullptr, FILE_BEGIN) ||
        !WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) || written != text.size() || !SetEndOfFile(h) ||
        !FlushFileBuffers(h))
        return Status::fail("ws.lock.io", lastErrorText("cannot write the lock description"));
    return okStatus();
}

Status writeBytes(HANDLE h, const std::string& text) {  // MG-2278
    LARGE_INTEGER zero{};
    DWORD written = 0;
    if (!SetFilePointerEx(h, zero, nullptr, FILE_BEGIN) ||
        (!text.empty() && (!WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) || written != text.size())) ||
        !SetEndOfFile(h) || !FlushFileBuffers(h))
        return Status::fail("ws.lock.io", lastErrorText("cannot write the lock description back"));
    return okStatus();
}
#else
constexpr off_t kLockOffset = off_t(1) << 40;

std::string errnoText(const char* what, int err) { return std::string(what) + " (" + std::strerror(err) + ")"; }

std::string lockPathOf(const std::string& dir) {
    return QDir(QString::fromUtf8(dir.c_str())).filePath(QString::fromLatin1(kLockFileName)).toLocal8Bit().toStdString();
}

// F_OFD_SETLK on the lock byte: type F_WRLCK, F_RDLCK or F_UNLCK. Returns 0 or the errno value.
int lockByte(int fd, short type) {
    struct flock fl {};
    fl.l_type = type;
    fl.l_whence = SEEK_SET;
    fl.l_start = kLockOffset;
    fl.l_len = 1;
    fl.l_pid = 0;  // required for open-file-description locks
    return fcntl(fd, F_OFD_SETLK, &fl) == 0 ? 0 : errno;
}

Result<std::string> readDescription(int fd) {
    std::string buf(kMaxDescriptionBytes, '\0');
    ssize_t got = 0;
    do {
        got = pread(fd, buf.data(), buf.size(), 0);
    } while (got < 0 && errno == EINTR);
    if (got < 0) return Result<std::string>::fail("ws.lock.io", errnoText("read failed", errno));
    buf.resize(static_cast<std::size_t>(got));
    return buf;
}

Status writeDescription(int fd, const LockHolder& self) {
    const std::string text = descriptionText(self);
    ssize_t written = 0;
    do {
        written = pwrite(fd, text.data(), text.size(), 0);
    } while (written < 0 && errno == EINTR);
    if (written != static_cast<ssize_t>(text.size()) || ftruncate(fd, static_cast<off_t>(text.size())) != 0 || fsync(fd) != 0)
        return Status::fail("ws.lock.io", errnoText("cannot write the lock description", errno));
    return okStatus();
}

Status writeBytes(int fd, const std::string& text) {  // MG-2278
    ssize_t written = 0;
    if (!text.empty()) do {
            written = pwrite(fd, text.data(), text.size(), 0);
        } while (written < 0 && errno == EINTR);
    if (written != static_cast<ssize_t>(text.size()) || ftruncate(fd, static_cast<off_t>(text.size())) != 0 || fsync(fd) != 0)
        return Status::fail("ws.lock.io", errnoText("cannot write the lock description back", errno));
    return okStatus();
}
#endif

}  // namespace

ProjectLock::ProjectLock(std::unique_ptr<Handle> h, LockHolder self) : handle_(std::move(h)), self_(std::move(self)) {}

ProjectLock::~ProjectLock() { (void)release(); }

#ifdef _WIN32
bool ProjectLock::held() const { return handle_ && handle_->file != INVALID_HANDLE_VALUE; }

Status ProjectLock::release() {
    if (!held()) return okStatus();
    LockHolder done = self_;
    done.released = true;
    Status s = writeDescription(handle_->file, done);
    OVERLAPPED ov{};
    ov.OffsetHigh = kLockOffsetHigh;
    UnlockFileEx(handle_->file, 0, 1, 0, &ov);
    CloseHandle(handle_->file);
    handle_->file = INVALID_HANDLE_VALUE;
    if (s.ok()) self_.released = true;
    return s;
}

Status ProjectLock::releaseAsFound() {
    if (!held()) return okStatus();
    Status s = writeBytes(handle_->file, handle_->found);
    OVERLAPPED ov{};
    ov.OffsetHigh = kLockOffsetHigh;
    UnlockFileEx(handle_->file, 0, 1, 0, &ov);
    CloseHandle(handle_->file);
    handle_->file = INVALID_HANDLE_VALUE;
    return s;
}

Result<LockAttempt> ProjectLock::tryAcquire(const std::string& workspaceDir, const std::string& appVersion) {
    using R = Result<LockAttempt>;
    if (!QFileInfo(QString::fromUtf8(workspaceDir.c_str())).isDir()) return R::fail("ws.lock.dir", "the workspace directory does not exist");
    const std::wstring path = lockPathOf(workspaceDir);
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return R::fail("ws.lock.io", lastErrorText("cannot open the workspace lock file"));
    OVERLAPPED ov{};
    ov.OffsetHigh = kLockOffsetHigh;
    const bool locked = LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &ov) != 0;
    const DWORD lockError = locked ? 0 : GetLastError();
    auto text = readDescription(h);
    LockAttempt out;
    bool readable = true;
    std::optional<LockHolder> described = text.ok() ? parseDescription(text.value(), readable) : std::nullopt;
    if (!text.ok()) readable = false;
    out.diagnosis.holder = described;
    out.diagnosis.descriptionReadable = readable;
    if (!locked) {
        CloseHandle(h);
        if (lockError != ERROR_LOCK_VIOLATION && lockError != ERROR_IO_PENDING)
            return R::fail("ws.lock.io", "cannot lock the workspace (Windows error " + std::to_string(lockError) + ")");
        diagnoseHeldByOther(out, described);
        return out;
    }
    diagnoseAcquired(out, readable, described);
    LockHolder self = makeSelf(static_cast<std::uint32_t>(GetCurrentProcessId()), appVersion);
    if (auto s = writeDescription(h, self); !s.ok()) {
        UnlockFileEx(h, 0, 1, 0, &ov);
        CloseHandle(h);
        return s.error();
    }
    auto handle = std::make_unique<Handle>();
    handle->file = h;
    if (text.ok()) handle->found = text.value();
    out.lock.reset(new ProjectLock(std::move(handle), std::move(self)));
    return out;
}

Result<LockProbe> probeLock(const std::string& workspaceDir) {
    using R = Result<LockProbe>;
    if (!QFileInfo(QString::fromUtf8(workspaceDir.c_str())).isDir()) return R::fail("ws.lock.dir", "the workspace directory does not exist");
    LockProbe out;
    const std::wstring path = lockPathOf(workspaceDir);
    // Read access only and OPEN_EXISTING: the probe never creates, truncates or writes the lock file.
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) {
            out.message = "No session holds the workspace.";
            return out;
        }
        return R::fail("ws.lock.io", lastErrorText("cannot open the workspace lock file"));
    }
    out.lockFileExists = true;
    OVERLAPPED ov{};
    ov.OffsetHigh = kLockOffsetHigh;
    // A shared lock fails immediately while a writer holds the exclusive lock; when it succeeds it is released at once.
    const bool shared = LockFileEx(h, LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &ov) != 0;
    const DWORD lockError = shared ? 0 : GetLastError();
    if (shared) UnlockFileEx(h, 0, 1, 0, &ov);
    auto text = readDescription(h);
    CloseHandle(h);
    if (!shared && lockError != ERROR_LOCK_VIOLATION && lockError != ERROR_IO_PENDING)
        return R::fail("ws.lock.io", "cannot probe the workspace lock (Windows error " + std::to_string(lockError) + ")");
    bool readable = true;
    out.holder = text.ok() ? parseDescription(text.value(), readable) : std::nullopt;
    out.descriptionReadable = text.ok() && readable;
    out.held = !shared;
    describeProbe(out);
    return out;
}
#else
bool ProjectLock::held() const { return handle_ && handle_->fd >= 0; }

Status ProjectLock::release() {
    if (!held()) return okStatus();
    LockHolder done = self_;
    done.released = true;
    Status s = writeDescription(handle_->fd, done);
    (void)lockByte(handle_->fd, F_UNLCK);
    ::close(handle_->fd);
    handle_->fd = -1;
    if (s.ok()) self_.released = true;
    return s;
}

Status ProjectLock::releaseAsFound() {
    if (!held()) return okStatus();
    Status s = writeBytes(handle_->fd, handle_->found);
    (void)lockByte(handle_->fd, F_UNLCK);
    ::close(handle_->fd);
    handle_->fd = -1;
    return s;
}

Result<LockAttempt> ProjectLock::tryAcquire(const std::string& workspaceDir, const std::string& appVersion) {
    using R = Result<LockAttempt>;
    if (!QFileInfo(QString::fromUtf8(workspaceDir.c_str())).isDir()) return R::fail("ws.lock.dir", "the workspace directory does not exist");
    const std::string path = lockPathOf(workspaceDir);
    const int fd = ::open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0) return R::fail("ws.lock.io", errnoText("cannot open the workspace lock file", errno));
    const int lockError = lockByte(fd, F_WRLCK);
    const bool locked = lockError == 0;
    auto text = readDescription(fd);
    LockAttempt out;
    bool readable = true;
    std::optional<LockHolder> described = text.ok() ? parseDescription(text.value(), readable) : std::nullopt;
    if (!text.ok()) readable = false;
    out.diagnosis.holder = described;
    out.diagnosis.descriptionReadable = readable;
    if (!locked) {
        ::close(fd);
        if (lockError != EAGAIN && lockError != EACCES) return R::fail("ws.lock.io", errnoText("cannot lock the workspace", lockError));
        diagnoseHeldByOther(out, described);
        return out;
    }
    diagnoseAcquired(out, readable, described);
    LockHolder self = makeSelf(static_cast<std::uint32_t>(::getpid()), appVersion);
    if (auto s = writeDescription(fd, self); !s.ok()) {
        (void)lockByte(fd, F_UNLCK);
        ::close(fd);
        return s.error();
    }
    auto handle = std::make_unique<Handle>();
    handle->fd = fd;
    if (text.ok()) handle->found = text.value();
    out.lock.reset(new ProjectLock(std::move(handle), std::move(self)));
    return out;
}

Result<LockProbe> probeLock(const std::string& workspaceDir) {
    using R = Result<LockProbe>;
    if (!QFileInfo(QString::fromUtf8(workspaceDir.c_str())).isDir()) return R::fail("ws.lock.dir", "the workspace directory does not exist");
    LockProbe out;
    const std::string path = lockPathOf(workspaceDir);
    // Read access only, never O_CREAT or O_TRUNC: the probe never creates, truncates or writes the lock file.
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        if (errno == ENOENT) {
            out.message = "No session holds the workspace.";
            return out;
        }
        return R::fail("ws.lock.io", errnoText("cannot open the workspace lock file", errno));
    }
    out.lockFileExists = true;
    // A shared lock fails immediately while a writer holds the exclusive lock; when it succeeds it is released at once.
    const int lockError = lockByte(fd, F_RDLCK);
    const bool shared = lockError == 0;
    if (shared) (void)lockByte(fd, F_UNLCK);
    auto text = readDescription(fd);
    ::close(fd);
    if (!shared && lockError != EAGAIN && lockError != EACCES)
        return R::fail("ws.lock.io", errnoText("cannot probe the workspace lock", lockError));
    bool readable = true;
    out.holder = text.ok() ? parseDescription(text.value(), readable) : std::nullopt;
    out.descriptionReadable = text.ok() && readable;
    out.held = !shared;
    describeProbe(out);
    return out;
}
#endif

namespace {
// A creation that stopped halfway leaves a small file; a bigger one with a journal is a song and is not copied to look.
constexpr qint64 kUnfinishedLimit = 8 * 1024 * 1024;

// True only when the song file was read and holds no song. Every doubt (in use, unreadable, damaged) is false: the open
// that follows has its own checks and words for those.
bool readsAsNoSong(const std::string& dir, const QString& db) {
    if (songOpenInThisProcess(db.toStdString())) return false;
    if (QFileInfo(db + QStringLiteral("-journal")).size() > 0) return false;
    const qint64 journal = QFileInfo(db + QStringLiteral("-wal")).size();
    if (journal == 0) {
        const auto none = SqliteWorkspaceStore::holdsNoSong(db.toStdString());
        return none.ok() ? none.value() : none.error().code == "ws.store.not_workspace";  // another program's database
    }
    // The journal holds the newest changes, and reading both in place would write the journal's index file. So a small
    // pair that no session holds is copied to a scratch folder and read there.
    if (QFileInfo(db).size() + journal > kUnfinishedLimit) return false;
    if (const auto probe = probeLock(dir); !probe.ok() || probe->held) return false;
    std::error_code ec;
    const auto temp = mg::platform::noFollowTempDirectory(ec);
    if (ec) return false;
    const QTemporaryDir scratch(QDir(QString::fromStdU16String(temp.u16string())).filePath(QStringLiteral("mg-open-XXXXXX")));
    if (!scratch.isValid()) return false;
    const QString copy = scratch.filePath(QString::fromLatin1(kDatabaseFileName));
    if (!QFile::copy(db, copy) || !QFile::copy(db + QStringLiteral("-wal"), copy + QStringLiteral("-wal"))) return false;
    QFile::setPermissions(copy, QFile::ReadOwner | QFile::WriteOwner);
    QFile::setPermissions(copy + QStringLiteral("-wal"), QFile::ReadOwner | QFile::WriteOwner);
    {
        SqliteOptions options;
        options.readOnly = true;
        options.integrityCheckOnly = true;
        auto store = SqliteWorkspaceStore::open(copy.toStdString(), options);
        if (!store.ok()) return false;
        const auto none = store.value()->withoutSong();
        return none.ok() && none.value();
    }
}
}  // namespace

Status requireSong(const std::string& dir) {
    const QString folder = QString::fromUtf8(dir.c_str());
    if (!QFileInfo(folder).isDir()) return Status::fail("ws.open.no_folder", "This song folder does not exist. Nothing was created.");
    const QString db = QDir(folder).filePath(QString::fromLatin1(kDatabaseFileName));
    const QFileInfo file(db);
    if (!file.isFile())
        return Status::fail("ws.open.no_song_file",
                            "The song file isn't in this folder (yet). If the folder is synchronised, wait until it is complete.");
    if (file.size() == 0 || readsAsNoSong(dir, db))
        return Status::fail("ws.open.unfinished",
                            "The song file in this folder holds no finished song: it is empty, or making it was interrupted. "
                            "Nothing was changed. If the folder is synchronised, wait until it is complete.");
    return okStatus();
}

bool songFileNotReadable(const std::string& code) { return code == "ws.open.held" || code == "ws.open.online_only"; }

Result<std::unique_ptr<SqliteWorkspaceStore>> openSongFile(const std::string& dbPath, const SqliteOptions& options) {
    using R = Result<std::unique_ptr<SqliteWorkspaceStore>>;
    using platform::FileState;
    const auto file = pathFromUtf8(dbPath);
    R store = SqliteWorkspaceStore::open(dbPath, options);
    const auto state = [&] {  // asked only when the file couldn't be read; "busy" is a session of this program and has its own words
        // A file that another program lets others only read is opened by SQLite for reading without a word; whoever wants to
        // write finds it held (MG-4859 clarification).
        if (store.ok()) return !options.readOnly && platform::fileStateNow(file, true) == FileState::Held ? FileState::Held : FileState::Unknown;
        if (!songCouldNotBeRead(store.error().code) || store.error().code == "ws.store.busy") return FileState::Unknown;
        for (const char* part : {"", "-wal", "-shm"}) {
            auto name = file;
            name += part;
            if (const FileState s = platform::fileStateNow(name, !options.readOnly); s != FileState::Unknown) return s;
        }
        return FileState::Unknown;
    };
    FileState now = state();
    if (now == FileState::Held) {
        const platform::PersonFileWait wait;
        (void)platform::tryWhileHeld({file}, [&] {
            if (now == FileState::Held) {
                store = SqliteWorkspaceStore::open(dbPath, options);
                now = state();
            }
            return now != FileState::Held;
        });
    }
    if (now == FileState::Held)
        return R::fail("ws.open.held", "Another program (often a virus scanner or OneDrive) is using the song file. Nothing was changed. Try again in a moment.");
    if (now == FileState::OnlineOnly)
        return R::fail("ws.open.online_only", "This song file is only online. Connect to the internet and try again. Nothing was changed.");
    return store;
}

Result<OpenedWorkspace> openExistingWorkspaceDirectory(const std::string& dir, const std::string& appVersion) {
    if (auto song = requireSong(dir); !song.ok()) return song.error();
    return openWorkspaceDirectory(dir, appVersion);
}

Result<OpenedWorkspace> openWorkspaceDirectory(const std::string& dir, const std::string& appVersion) {
    auto attempt = ProjectLock::tryAcquire(dir, appVersion);
    if (!attempt.ok()) return attempt.error();
    const std::string db = QDir(QString::fromUtf8(dir.c_str())).filePath(QString::fromLatin1(kDatabaseFileName)).toUtf8().toStdString();
    OpenedWorkspace ws;
    ws.diagnosis = attempt->diagnosis;
    SqliteOptions options;
    options.readOnly = !attempt->lock;
    options.checkBeforeUpgrade = !options.readOnly;  // MG-4961
    auto store = openSongFile(db, options);
    if (!store.ok()) return store.error();  // the lock (if any) is released by its destructor
    ws.store = std::shared_ptr<SqliteWorkspaceStore>(std::move(store).take());
    ws.lock = std::move(attempt->lock);
    ws.readOnly = !ws.lock;
    return ws;
}

Result<bool> tryUpgrade(OpenedWorkspace& ws, const std::string& dir, const std::string& appVersion) {
    if (!ws.readOnly && ws.lock && ws.lock->held()) return true;
    if (auto song = requireSong(dir); !song.ok()) return song.error();  // MG-4856
    auto attempt = ProjectLock::tryAcquire(dir, appVersion);
    if (!attempt.ok()) return attempt.error();
    ws.diagnosis = attempt->diagnosis;
    if (!attempt->lock) return false;
    const std::string db = QDir(QString::fromUtf8(dir.c_str())).filePath(QString::fromLatin1(kDatabaseFileName)).toUtf8().toStdString();
    ws.store.reset();  // close the read-only connection first
    SqliteOptions options;
    options.checkBeforeUpgrade = true;  // MG-4961
    auto store = openSongFile(db, options);
    if (!store.ok()) {
        SqliteOptions ro;
        ro.readOnly = true;
        auto back = SqliteWorkspaceStore::open(db, ro);
        if (back.ok()) ws.store = std::shared_ptr<SqliteWorkspaceStore>(std::move(back).take());
        return store.error();
    }
    ws.store = std::shared_ptr<SqliteWorkspaceStore>(std::move(store).take());
    ws.lock = std::move(attempt->lock);
    ws.readOnly = false;
    return true;
}

}  // namespace mg::ws
