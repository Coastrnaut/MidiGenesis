#pragma once
// Per-project lock (MG-325). Contract: specs/325-mg-325-per-project-locking/contracts/project-lock.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("A project lock file admits one writer instance; a second instance opens
// read-only"). Ownership is decided only by an operating-system byte-range lock on <dir>/workspace.lock, which the OS
// releases when the holding process ends (crash included), so a lock can never stay held by a dead process. The file
// body is a small JSON description of the holder (process number, application, version, UTC start, random session,
// state) used only for diagnosis; it never contains a host name, user name or path. A live holder's lock is never
// taken, deleted or overwritten. Library mg_workspace_qt (Windows); this header includes no Qt or Windows headers.
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::ws {

inline constexpr const char* kLockSchema = "mg.workspace.lock/1";
inline constexpr const char* kLockFileName = "workspace.lock";
inline constexpr const char* kDatabaseFileName = "workspace.sqlite";

enum class LockStatus { Acquired, HeldByOther };

struct LockHolder {
    std::uint32_t pid = 0;
    std::string app;         // "MidiGenesis"
    std::string appVersion;  // <= 32 bytes
    UtcTime startedAt;
    std::string session;     // 32 lowercase hex characters
    bool released = false;   // description "state": "released" | "held"
};

struct LockDiagnosis {
    LockStatus status = LockStatus::HeldByOther;
    // HeldByOther: the current holder's description. Acquired: the previous description, if one was present.
    std::optional<LockHolder> holder;
    bool previousSessionCrashed = false;  // Acquired, and the previous description still said "held"
    bool descriptionReadable = true;      // false when a description existed but could not be parsed
    std::string message;                  // one human-readable sentence (no paths)
};

class ProjectLock;

struct LockAttempt {
    std::unique_ptr<ProjectLock> lock;  // null when held by another session
    LockDiagnosis diagnosis;
};

class ProjectLock {
public:
    // Errors: ws.lock.dir (directory missing), ws.lock.io (lock file cannot be opened, read or written).
    static Result<LockAttempt> tryAcquire(const std::string& workspaceDir, const std::string& appVersion);
    ~ProjectLock();
    ProjectLock(const ProjectLock&) = delete;
    ProjectLock& operator=(const ProjectLock&) = delete;

    const LockHolder& self() const { return self_; }
    bool held() const;
    // Marks the description released, unlocks and closes. Idempotent; also run by the destructor.
    Status release();
    // MG-2278 (FR-002): a declined recovery leaves the session marker as it was: the lock file gets back the bytes it had before
    // this session wrote its own description; then unlocks and closes. Idempotent.
    Status releaseAsFound();

    struct Handle;

private:
    ProjectLock(std::unique_ptr<Handle> h, LockHolder self);
    std::unique_ptr<Handle> handle_;
    LockHolder self_;
};

struct OpenedWorkspace {
    std::unique_ptr<ProjectLock> lock;            // null when read-only
    std::shared_ptr<SqliteWorkspaceStore> store;  // opened on the calling thread
    bool readOnly = true;
    LockDiagnosis diagnosis;
};

// MG-332: read-only diagnosis for inspection tools. Opens <dir>/workspace.lock for reading only (never creating,
// truncating or writing it), takes a shared lock on the lock byte with fail-immediately and releases it at once, and
// reads the holder description. `held` is true while a writer holds the exclusive lock. The momentary shared lock can
// make a writer that starts in that same instant open read-only (the existing, safe fallback). Errors: ws.lock.dir, ws.lock.io.
struct LockProbe {
    bool lockFileExists = false;
    bool held = false;
    std::optional<LockHolder> holder;
    bool descriptionReadable = true;
    std::string message;  // one sentence, no paths
};
Result<LockProbe> probeLock(const std::string& workspaceDir);

// MG-4856, ruling 298: opening never creates a song. Asked before every open that is not New Song or an import; ok when
// `dir` holds a song file. It creates and changes nothing: no database, no lock file, no journal helper file. A file that
// cannot be read now is left to the open itself. Errors: ws.open.no_folder, ws.open.no_song_file (a synchronised folder
// may still be waiting for it), ws.open.unfinished (an empty file, or a database whose creation never finished).
Status requireSong(const std::string& dir);
// requireSong, then openWorkspaceDirectory: for every caller that must not make a song.
Result<OpenedWorkspace> openExistingWorkspaceDirectory(const std::string& dir, const std::string& appVersion);

// MG-4859: opens the song file and tries again while another program holds it (platform::PersonFileWait: 5 s, on the window's thread 1 s).
// Held for longer: ws.open.held. A file of a synchronised folder that can't be fetched now: ws.open.online_only, at once. Neither says
// anything about damage, and nothing was changed. Every other error is the store's own.
Result<std::unique_ptr<SqliteWorkspaceStore>> openSongFile(const std::string& dbPath, const SqliteOptions& options);
bool songFileNotReadable(const std::string& code);  // one of these two codes

// New Song and imports only (every other caller uses openExistingWorkspaceDirectory).
// Acquires the project lock and opens <dir>/workspace.sqlite writable (created when new), or, when another session
// holds the lock, opens it read-only and returns the holder diagnosis. Errors: ws.lock.*, store errors.
Result<OpenedWorkspace> openWorkspaceDirectory(const std::string& dir, const std::string& appVersion);
// Explicit, user-requested handoff: becomes the writer only if the lock is free now (true); otherwise stays read-only
// and refreshes the diagnosis (false). Already a writer: true.
Result<bool> tryUpgrade(OpenedWorkspace& ws, const std::string& dir, const std::string& appVersion);

}  // namespace mg::ws
