// MG-325: per-project lock (Win32 byte-range lock + holder description). See
// include/midigenesis/workspace_qt/project_lock.h and specs/325-mg-325-per-project-locking/contracts/project-lock.md.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "midigenesis/workspace_qt/project_lock.h"

#include <QDir>
#include <QFileInfo>
#include <QString>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/ids.h"

namespace mg::ws {

struct ProjectLock::Handle {
    HANDLE file = INVALID_HANDLE_VALUE;
};

namespace {

// The locked byte lies far beyond the description, so other processes can still read the description (S474: an
// exclusive range lock only denies access to that range; locking beyond end of file is allowed).
constexpr DWORD kLockOffsetHigh = 0x100;  // offset 2^40
constexpr DWORD kMaxDescription = 4096;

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
    Json j = Json::object();
    j["schema"] = kLockSchema;
    j["pid"] = Json(static_cast<std::int64_t>(self.pid));
    j["app"] = self.app;
    j["appVersion"] = self.appVersion;
    j["startedAt"] = formatUtc(self.startedAt);
    j["session"] = self.session;
    j["state"] = self.released ? "released" : "held";
    const std::string text = j.dump();
    LARGE_INTEGER zero{};
    DWORD written = 0;
    if (!SetFilePointerEx(h, zero, nullptr, FILE_BEGIN) ||
        !WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) || written != text.size() || !SetEndOfFile(h) ||
        !FlushFileBuffers(h))
        return Status::fail("ws.lock.io", lastErrorText("cannot write the lock description"));
    return okStatus();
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

}  // namespace

ProjectLock::ProjectLock(std::unique_ptr<Handle> h, LockHolder self) : handle_(std::move(h)), self_(std::move(self)) {}

ProjectLock::~ProjectLock() { (void)release(); }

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
        out.diagnosis.status = LockStatus::HeldByOther;
        out.diagnosis.message = described ? "The workspace is open in another MidiGenesis session (" + describe(*described) +
                                                "); it is opened read-only."
                                          : "The workspace is open in another session; it is opened read-only.";
        return out;
    }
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
    LockHolder self;
    self.pid = static_cast<std::uint32_t>(GetCurrentProcessId());
    self.app = "MidiGenesis";
    self.appVersion = appVersion.substr(0, 32);
    self.startedAt = utcNow();
    self.session = newSession();
    if (auto s = writeDescription(h, self); !s.ok()) {
        UnlockFileEx(h, 0, 1, 0, &ov);
        CloseHandle(h);
        return s.error();
    }
    auto handle = std::make_unique<Handle>();
    handle->file = h;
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
    if (out.held)
        out.message = out.holder ? "The workspace is open in another MidiGenesis session (" + describe(*out.holder) + ")."
                                 : "The workspace is open in another session.";
    else if (out.holder && !out.holder->released)
        out.message = "No session holds the workspace; the previous session (" + describe(*out.holder) + ") ended without closing it.";
    else
        out.message = "No session holds the workspace.";
    return out;
}

Result<OpenedWorkspace> openWorkspaceDirectory(const std::string& dir, const std::string& appVersion) {
    auto attempt = ProjectLock::tryAcquire(dir, appVersion);
    if (!attempt.ok()) return attempt.error();
    const std::string db = QDir(QString::fromUtf8(dir.c_str())).filePath(QString::fromLatin1(kDatabaseFileName)).toUtf8().toStdString();
    OpenedWorkspace ws;
    ws.diagnosis = attempt->diagnosis;
    SqliteOptions options;
    options.readOnly = !attempt->lock;
    auto store = SqliteWorkspaceStore::open(db, options);
    if (!store.ok()) return store.error();  // the lock (if any) is released by its destructor
    ws.store = std::shared_ptr<SqliteWorkspaceStore>(std::move(store).take());
    ws.lock = std::move(attempt->lock);
    ws.readOnly = !ws.lock;
    return ws;
}

Result<bool> tryUpgrade(OpenedWorkspace& ws, const std::string& dir, const std::string& appVersion) {
    if (!ws.readOnly && ws.lock && ws.lock->held()) return true;
    auto attempt = ProjectLock::tryAcquire(dir, appVersion);
    if (!attempt.ok()) return attempt.error();
    ws.diagnosis = attempt->diagnosis;
    if (!attempt->lock) return false;
    const std::string db = QDir(QString::fromUtf8(dir.c_str())).filePath(QString::fromLatin1(kDatabaseFileName)).toUtf8().toStdString();
    ws.store.reset();  // close the read-only connection first
    auto store = SqliteWorkspaceStore::open(db);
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
