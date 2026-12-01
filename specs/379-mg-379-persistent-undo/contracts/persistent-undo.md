# Contract: persistent undo (MG-379)

`include/midigenesis/workspace/service.h`:

```cpp
struct UndoState {
    std::optional<RevisionId> undoTarget, redoTarget;  // content the next undo / redo restores
    std::size_t undoDepth = 0, redoDepth = 0;
    bool canUndo() const { return undoTarget.has_value(); }
    bool canRedo() const { return redoTarget.has_value(); }
};
class WorkspaceService {
    // Durable undo/redo state of a branch head (one snapshot). Errors: ws.service.branch, ws.service.metadata
    // (damaged history record), ws.store.*.
    Result<UndoState> undoState(std::string_view branch);
};
```

Commit rules (stage and commit): kind undo/redo requires `restoreTarget` (set by `restore`) equal to the current undo
(redo) top, else `ws.service.undo` and nothing is stored. Kind restore stays free to target any retained version and is
itself undoable.

`DocumentBridge` (document_bridge.h): `canUndo()/canRedo()/undo()/redo()` use the durable state; `undoState()` returns
the cached state; `attach`, every successful commit and `refresh()` re-read it. `refresh()` no longer clears anything.
`kMaxBridgeUndo` is removed (depth is unbounded and reported). Errors unchanged: `ws.bridge.empty`, `ws.service.*`.

Damaged undo records (`ws.service.metadata`): `undoState` reports them; undo/redo are refused; ordinary changes start
fresh stacks; `DocumentBridge` treats the state as empty so the document still opens and saves.
