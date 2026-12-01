# Data model: MG-379 Persistent undo

No new table. `revision.committed` payload gains:

```json
"history": {
  "undo": "<rev id of the version that pushed the undo top>" | null,
  "redo": "<rev id of the version that pushed the redo top>" | null,
  "push": {"value": "<rev id>", "next": "<rev id>" | null, "depth": 1..}
}
```

- A stack node is the `push` object of the version that created it; its identity is that version's id.
- `value`: the version an undo/redo of this node restores; `next`: the node below; `depth`: stack size with this node.

Transitions for a new version R on a branch whose head is P (H = history of P; empty when P has none or when P is
the branch's fork point, i.e. was committed on another branch - each branch starts with empty stacks):

| Kind of R | push of R | undo(R) | redo(R) |
|---|---|---|---|
| undo (target must equal node(H.undo).value) | {P, H.redo, depth(H.redo)+1} | node(H.undo).next | R |
| redo (target must equal node(H.redo).value) | {P, H.undo, depth(H.undo)+1} | R | node(H.redo).next |
| any other kind | {P, H.undo, depth(H.undo)+1} | R | null |

`UndoState` (service.h): undoTarget?, redoTarget?, undoDepth, redoDepth; canUndo()/canRedo().
