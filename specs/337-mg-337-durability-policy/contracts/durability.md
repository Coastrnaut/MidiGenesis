# Contract: durability policy and save status (MG-337)

## Core: `include/midigenesis/workspace/durability.h` (mg_core, Qt-free)

```cpp
namespace mg::ws {
inline constexpr std::string_view kDurabilityEventKind = "durability.verified";
enum class DurabilityClass { Durable, Fallback, ReadOnly, Refused };
std::string_view durabilityClassName(DurabilityClass c);   // durable | fallback | read_only | refused
struct EffectiveModes { std::string sqliteVersion, journalMode; int synchronous = 0; bool foreignKeys = false; bool readOnly = false; };
struct DurabilityRequest { bool readOnly = false; bool allowRollbackFallback = false; bool networkPath = false; };
struct DurabilityReport { EffectiveModes modes; DurabilityClass cls; std::vector<std::string> warnings; std::optional<Error> refusal; };
DurabilityReport assessDurability(const EffectiveModes& m, const DurabilityRequest& r);
bool isNetworkPath(std::string_view utf8Path);
std::string durabilityEventPayload(const DurabilityReport& r);   // JSON, sorted keys, no path

enum class SaveState { Clean, Pending, Saving, Saved, Failed };
std::string_view saveStateName(SaveState s);                      // clean | pending | saving | saved | failed
struct SaveView { SaveState state; bool saving; std::optional<RevisionToken> token; std::optional<Error> error; std::uint64_t failures; };
class SaveTracker {                                                // thread-safe
public:
    void markPending();
    void beginSave();
    void committed(const RevisionToken& token);                    // the ONLY transition to Saved
    void failed(const Error& error);                               // sticky
    template <class T> void finish(const Result<T>& r);            // committed(r.token) or failed(r.error)
    SaveView view() const;
    bool criticalPersistenceAvailable() const;                     // false while Failed
};
}
```

Rules: `committed` from Failed clears the error; `markPending`/`beginSave` never clear Failed.

## Adapter: `SqliteWorkspaceStore` (mg_workspace_qt)

- `SqliteOptions::allowRollbackFallback` (default false); `SqliteOptions::simulateWalUnavailableForTest` (default false).
- `open()` errors added: `ws.store.durability` (journal mode not usable); existing `ws.store.pragma` for synchronous
  below FULL or foreign keys off.
- `const DurabilityReport& durability() const` - report computed at open.
- Writable open appends one `durability.verified` event in its own transaction before returning when the latest
  recorded payload differs from the current report (or none exists); otherwise it writes nothing.
- `struct StatementInfo { int index; std::string sql; };`
  `using StatementHook = std::function<std::optional<Error>(const StatementInfo&)>;`
  `void setStatementHookForTest(StatementHook hook);` - invoked before each statement inside a write transaction
  (including COMMIT, excluding BEGIN and ROLLBACK). A returned error replaces execution of that statement.

## Writer queue

`void WriterQueue::setSaveTracker(SaveTracker* tracker)` - commit and restore jobs: `beginSave()` when the job starts on
the writer thread, `finish(result)` after the service returned (after the store commit). nullptr disables.
