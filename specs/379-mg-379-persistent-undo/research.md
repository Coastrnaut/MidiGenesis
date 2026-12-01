# Research: MG-379 Persistent undo

Source S654 (GNU Emacs Manual, Undo) is registered in docs/research/sources.json and docs/research/source-register.md;
S521 (QUndoStack, MG-327) remains the reference for "a new edit clears redo". Round 3 note:
docs/round3/research/mg-379-persistent-undo.md.

## Decision 1: Undo appends; stacks keep familiar semantics

- **Decision**: Undo/redo append versions equal to their targets; the undo/redo stacks follow common editor semantics
  (new change clears redo).
- **Rationale**: Emacs treats undo as changes in history (S654) - nothing is lost; QUndoStack (S521) gives the familiar
  redo behaviour musicians expect from DAWs.
- **Alternatives considered**: Emacs-only undo of undos (unfamiliar redo); moving the head back (rewrites history).

## Decision 2: Durable persistent stacks

- **Decision**: Record per version the stack tops and the node it pushed; nodes are immutable and shared.
- **Rationale**: Exact state after restart with constant reads; no replay window.
- **Alternatives considered**: Replay first-parent history on attach (cost grows with history; a bounded window can
  change the result); store the full stacks per version (payload grows without bound).

## Decision 3: Branch-wide, writer-independent undo

- **Decision**: Every change on the branch is undoable in order regardless of who made it; undo is a person action.
- **Rationale**: Keeps MG-327's intent (undo never jumps over a newer change) without per-session state.

## Decision 4: Versions before this feature

- **Decision**: A head without a recorded history has empty stacks.
- **Rationale**: Nothing is rewritten; undo history starts at the first version saved with MG-379.
