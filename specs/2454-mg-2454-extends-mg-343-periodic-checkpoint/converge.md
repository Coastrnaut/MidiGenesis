# Outside converge: MG-2454

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (1)

Chains:
- "S" studio open of a song workspace -> ws::scanRecovery (src/gui/document.cpp:1587; src/workspace/startup_recovery.cpp)
  fills the head time, the draft age (newer | older | same, include/midigenesis/workspace/startup_recovery.h:45, :72) and one
  restored item per draft key with its checkpoint time and id. grep over src/gui: nothing reads the new fields (draftAge,
  the per-item list, the head time); the display is the window split named in FR-010 (tasks T012, open).
- "P" studio session controls Resume (src/gui/session_controls_bar.cpp:197) -> orch::SessionControls
  (src/orchestration/session_controls.cpp:239) -> PauseControl::resume (src/orchestration/pause_resume.cpp:293, then the
  post-resume stage checkpoint :309-318 carrying the latest drafts; a failed write returns the storage error :313, :317).
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.r8_181.ac01, ac02, ac03 (tests/core_standalone/
checkpoint_residual_check.cpp); unchanged: core.workspace_checkpoint_standalone, core.workspace_recovery_standalone,
core.pause_resume, test_pause_resume, test_pause_resume_sqlite.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 report holds head time and draft time | S | backlog.r8_181.ac01; Passed | not shown to the person (FR-010 split) | no (report reached) |
| FR-002 draft age newer/older/same | S | backlog.r8_181.ac01; Passed | not shown | no |
| FR-003 no checkpoint: no draft time, no age | S | backlog.r8_181.ac01; Passed | n/a | no |
| FR-004 every draft key of the latest checkpoint listed with its time | S | backlog.r8_181.ac02 (planted-no-item-time rejected); Passed | not shown | no |
| FR-005 resume writes a stage checkpoint carrying the drafts | P (:309-318) | backlog.r8_181.ac03 (report.checkpoint, later than P, drafts equal); Passed | "Resumed from the saved records." (session_controls_bar.cpp:197) not checked | no |
| FR-006 failed post-resume checkpoint reports the storage error | P (:313, :317) | backlog.r8_181.ac03; Passed | n/a | no |
| FR-007 refused resumes write no checkpoint | P (refusals before :309) | backlog.r8_181.ac03 (read-only, closed, running, not the person); Passed | n/a | no |
| FR-008 old stores replay unchanged | S, P | core.workspace_checkpoint_standalone, core.workspace_recovery_standalone, test_pause_resume_sqlite; Passed | n/a | no |
| FR-009 no provider call; planted MG-343-as-passed fails | test only | backlog.r8_181.ac01..ac03 (plants); Passed | n/a | no |
| FR-010 studio display of the two times and per-item times | not built (split for the window slot; T012 open) | none | the age sentence and per-item times are never shown | yes (missing) |
| FR-011 report carries keys and times only | S | backlog.r8_181.ac02; Passed | n/a | no |
| SC-001 report shows draft time and saved-score time | S (report) | backlog.r8_181.ac01; Passed | not shown (FR-010) | counted with FR-010 |
| SC-002 every restored item names its checkpoint time | S | backlog.r8_181.ac02; Passed | n/a | no |
| SC-003 after resume the latest checkpoint is >= the resume | P | backlog.r8_181.ac03; Passed | n/a | no |
| SC-004 three tests fail on the planted run | test only | backlog.r8_181.ac01..ac03; Passed | n/a | no |
| SC-005 existing checkpoint/recovery/pause tests unchanged | n/a | the five tests above; Passed | n/a | no |

## Gaps
1. FR-010 (lost work, low-medium): the recovery report now knows whether the draft is newer or older than the saved score
   and which checkpoint each restored item came from, but the studio shows none of it, so at recovery the person still
   cannot tell an old draft from a new one. The spec itself makes this a window split; task T013 appended.
