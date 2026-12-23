# Research: MG-2501

## R1 What exists
- Roll accessibility (MG-530, pianoroll_accessible.cpp): Focus, SelectionWithin, NameChanged, ValueChanged on summary; no event says "an edit happened".
- Roll signals: editApplied(label) carries the gesture label ("Move"), not the undo text; editRefused(code, message) carries the shown refusal.
- AlertCenter (MG-537): status text always; announcement only with an active client; repeat guard per kind; AiChange clears it.
Decision: announce the undo label (describeEdit, "Move: 3 in track 1 Lead") from the editor, refusals from the widget's existing signal. Rationale: the undo label names tracks and counts; the gesture label alone does not. Alternative: announce editApplied's label (rejected: too little for a blind user).

## R2 Test hook
Decision: the test reads `AlertCenter::history()` for kind RollEdit, levels and texts, and installs an accessibility update handler (QAccessible::installUpdateHandler) to count announcement events while QAccessible is active; the planted fault is the build without the connection.
