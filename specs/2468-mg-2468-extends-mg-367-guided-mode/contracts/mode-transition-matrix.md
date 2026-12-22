# Contract: mode transition matrix

`const std::vector<ModeMatrixCell>& modeTransitionMatrix();` in `midigenesis/orchestration/mode_matrix.h` (mg_core, no Qt).
`ModeMatrixCell { SessionMode mode; TaskState from, to; Outcome outcome /* allowed | refused | gated */; std::string_view code; }`

Guided cells (from MG-367): queued→ready and ready→running `gated` `orch.guided.plan_pending`; running→succeeded with a stored candidate `gated` `orch.guided.approval_required`; every other move of `taskTransitionTable()` `allowed` (actor rules of MG-357 still apply).
Collaborative and autonomous cells are taken from their controllers' current `checkTransition` behaviour (MG-368/MG-369) and written down unchanged.
Test `core.mode_transition_matrix`: every cell is tried against the real controller; 0 mismatches.
