# Converge MG-1457
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: part A built, test green; reach gap below

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001/002 | `orchestration/full_song_workflow.cpp` stageError (`:681`), kept drafts, `stage_failure` in the report (`:290`) | core.candidate.salvage_plan_on_arrangement_failure | `FullSongOptions::salvageOnStageFailure` is set by no product caller (no CLI flag or studio option yet) |
| FR-003, SC-003 | salvage off returns the error as before | same (F2) | - |
| FR-004 | plan-stage failure stays an error | same (F1: kept without plan caught) | - |
| FR-005 | offline engine, planted read-only store | same | - |
| SC-001/002 | kept drafts exist; the plan exports to SMF and reads back | same | - |

```
PATH   library: runFullSongWorkflow with salvageOnStageFailure (no CLI flag yet: part B)
INPUT  a song whose store turns read-only at the orchestration stage
SEES   report.stage_failure {stage orchestration, code, message, kept [plan, foundation, rhythm]}
STORED the drafts already stored, unchanged; main unchanged
KILL   the failure itself is the cut: the kept drafts are the ones stored before it
NOT    salvage off: the same run returns the same error code as before
TEST   core.candidate.salvage_plan_on_arrangement_failure
```
Plant: planted-1457-salvage-ignored.patch. No red log yet: the planted build waited out the 30-minute token bound on 12-25 (slot8-g21/bp.log); the plant tasks stay open.
