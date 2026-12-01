# Contract: ProjectLock and openWorkspaceDirectory (MG-325)

Header `include/midigenesis/workspace_qt/project_lock.h` (library mg_workspace_qt; no Qt includes).

```text
enum class LockStatus { Acquired, HeldByOther };
struct LockHolder { uint32 pid; std::string app, appVersion; UtcTime startedAt; std::string session; bool released; };
struct LockDiagnosis { LockStatus status; std::optional<LockHolder> holder; bool previousSessionCrashed;
                       bool descriptionReadable; std::string message; };
struct LockAttempt { std::unique_ptr<ProjectLock> lock; LockDiagnosis diagnosis; };   // lock null when held by other
class ProjectLock {
  static Result<LockAttempt> tryAcquire(const std::string& workspaceDir, const std::string& appVersion);
  const LockHolder& self() const;
  Status release();          // writes state released, unlocks, closes; idempotent; also in the destructor
};
struct OpenedWorkspace { std::unique_ptr<ProjectLock> lock; std::shared_ptr<SqliteWorkspaceStore> store;
                         bool readOnly; LockDiagnosis diagnosis; };
Result<OpenedWorkspace> openWorkspaceDirectory(const std::string& dir, const std::string& appVersion);
Result<bool> tryUpgrade(OpenedWorkspace& ws, const std::string& dir, const std::string& appVersion);   // explicit handoff
```

Errors: `ws.lock.dir` (directory missing), `ws.lock.io` (cannot open/read/write the lock file), plus store errors.
openWorkspaceDirectory: writer -> opens/creates `<dir>/workspace.sqlite` writable; held by other -> opens it read-only
(a missing database with a held lock -> `ws.store.open`). tryUpgrade: free lock -> reopen writable, true; held -> false,
diagnosis updated; already writer -> true. The store is opened on the calling thread (MG-323 thread affinity).
