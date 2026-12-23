# Contract: mode transition matrix

`const std::vector<ModeMatrixCell>& modeTransitionMatrix();` in `midigenesis/orchestration/mode_matrix.h` (mg_core, no Qt).
`ModeMatrixCell { SessionMode mode; TaskState from, to; MatrixOutcome outcome /* allowed | gated */; std::string_view code; }`
No mode refuses one of the 23 table moves outright, so the cells are allowed or gated; a pair outside the MG-357 table stays refused (`orch.task.transition`) in every mode, and the test checks one such pair. (Amended 2026-12-22 at implementation: the "refused" outcome had no cell.)
Collaborative starts are gated `orch.collab.plan_pending` (then the milestones), autonomous starts `orch.auto.not_started` (then the limits); each cell is tried with no approval or start given.

Guided cells (from MG-367): queued→ready and ready→running `gated` `orch.guided.plan_pending`; running→succeeded with a stored candidate `gated` `orch.guided.approval_required`; every other move of `taskTransitionTable()` `allowed` (actor rules of MG-357 still apply).
Collaborative and autonomous cells are taken from their controllers' current `checkTransition` behaviour (MG-368/MG-369) and written down unchanged.
Test `core.mode_transition_matrix`: every cell is tried against the real controller; 0 mismatches.
