# Contract: DocumentBridge (mg_core) and StudioDocument attached mode

```cpp
namespace mg::ws {
inline constexpr std::size_t kMaxBridgeUndo = 200;
class DocumentBridge {
public:
    // Reads the head of `branch`. Errors: service snapshot errors (ws.service.branch, ws.blob.*, ...).
    static Result<DocumentBridge> attach(WorkspaceService& service, std::string branch = "main");
    const Snapshot& head() const;            // observed head (immutable value)
    const Composition& score() const;        // head().envelope.score
    std::string token() const;               // head().token.str()
    // Manual edit / lock change by the person. Errors: ws.bridge.noop, ws.service.{stale,locked,read_only,text}, ws.envelope.*, ws.store.*
    Result<CommitResult> edit(Composition edited, std::string label);
    // Approval of an assistant/workbench result prepared against `baseToken`. Errors: ws.bridge.token,
    // ws.bridge.noop, ws.service.{stale,locked,read_only}, ...
    Result<CommitResult> approve(Composition proposed, std::string_view baseToken, std::string label);
    // Any prepared envelope (MGL compile, workbench) with explicit kind and base token, as the person.
    Result<CommitResult> commitEnvelope(RevisionEnvelope proposed, ChangeKind kind, std::string_view baseToken, std::string label);
    bool canUndo() const; bool canRedo() const;
    Result<CommitResult> undo();             // ws.bridge.empty when nothing to undo
    Result<CommitResult> redo();
    Result<bool> refresh();                  // true when the head token changed
    const std::optional<Error>& lastError() const;  // sticky until the next success
};
}
```

All commits are made as `Actor::user()`; every check is the service's (`prepare`): stale token, lock summary changes
only by lock_change/undo/redo/restore, `orch::lockViolations`, envelope validation. Refusals leave `head()` unchanged.

StudioDocument (Qt):

| Member | Legacy mode | Attached mode |
|---|---|---|
| `comp()` | own composition | bridge `score()` |
| `apply(label, op, err)` | as before | op on a copy of the head; `edit()`; on stale: refresh, report |
| `setComposition(c, label)` | as before | `edit(c, label)` |
| `approve(c, baseToken, label, err)` | refused unless `baseToken == revisionToken()` | bridge `approve()` |
| `revisionToken()` | `legacy-<n>` | head token |
| `undo()/redo()` | UndoHistory | bridge undo/redo |
| `dirty()` | as before | false (every success is committed) |
| `save(path)` | as before | exports head score to .mgproj; path not adopted; workspace stays authoritative |
| `load(path)` | as before | imports the file as one version by the person (no-change import creates none); history kept |
| New (`setComposition(Composition{})`) | as before | one version by the person (undoable) |
| `attachWorkspace(dir, title)` | - | lock + SQLite store + service (create if empty) + bridge; held by another instance = opened read-only (not an error); Errors: doc.ws.attached, ws.lock.*, ws.store.*, ws.schema.*, ws.service.* |
| `lastErrorCode()` | empty | code of the last refusal |

Undo/redo notes: undo and redo are restore kinds, so undoing or redoing the person's own lock change is allowed (the
lock summary of the target version is restored with it). When `refresh()` observes a head committed by another writer,
the undo and redo lists are cleared; undo never jumps over another writer's change.
