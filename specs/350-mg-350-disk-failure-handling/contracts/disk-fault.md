# Contract: disk fault handling (`midigenesis/workspace/disk_fault.h`, mg_core)

```cpp
namespace mg::ws {
enum class DiskFaultKind { DiskFull, PermissionDenied, Locked, Io, Corrupt, Other };
std::string_view diskFaultKindName(DiskFaultKind);  // disk_full | permission_denied | locked | io | corrupt | other
struct DiskFault { DiskFaultKind kind; std::string code; std::string message; std::string action; };
DiskFault classifyStoreFailure(const Error& e);     // plain text, no paths

// <folder>/<safe title>-recovery-<yyyymmddThhmmssZ>.mgproj, "-2", "-3"... when taken. Never overwrites.
// Errors: ws.recovery.folder (missing / not a folder / the workspace folder), ws.recovery.write.
Result<std::string> writeRecoveryCopy(const std::string& folder, const Composition& music, UtcTime now,
                                      const std::string& workspaceFolder = {});
std::string suggestRecoveryFolder(const std::string& documentsFolder, const std::string& workspaceFolder);
}
```

SQLite adapter (test only): `Status SqliteWorkspaceStore::limitPagesForTest(std::int64_t maxPages)` sets the engine's
`max_page_count` on this connection (outside transactions).

Studio: `actionSaveRecoveryCopy` (Edit menu; folder prompt starting at `suggestRecoveryFolder`), `StudioDocument::
saveRecoveryCopy(const QString& folder, QString* path)`; save badge tooltip "<reason>. <action>. Choose Edit > Retry
save, or Edit > Save Recovery Copy to keep the music elsewhere."
