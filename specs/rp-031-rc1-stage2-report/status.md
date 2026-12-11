# Status: RP-031 RC1 stage 2 registered analysis and report (rescoped)

Date: 2026-12-10 ~19:35 EST. Base: research/paper 68ad87f43 working tree. Uncommitted (the research lead commits).
RP-031's ledger entry and recorded history are unchanged; the ledger status is the research lead's.

## Files written

- `docs/lab/research-review-audit/rp-031/fill-record.md` (deliverable now: pins, slot inventory, method-8 pins,
  empty trace table, empty non-writer review sheet)
- `specs/rp-031-rc1-stage2-report/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md,
  checklists/requirements.md, checklists/review.md

## Tasks

- Done (9/14): T001-T005, T009, T011, T012, T014 (converge: stage1-commands pin).
- Blocked (5): T006 (T6 and the last paid line), T007, T008 (after T006), T010 (non-writer review after the fill),
  T013 (FR-006/FR-007 checks after the fill).

## Findings

- Skeleton blob 3f1b638f (80cbdef5a): 288 empty cells (fixed tables 251; template rows §3 16, §4 11, T7 10 expand at
  fill; T7 becomes 300).
- Method-8 pins at 3190b5597: stats.py b037dabb..., experiment_stats_proportion.cpp 01b08b87..., midigenesis_ws.exe
  5d935f57... (manifest cddd8b152). Both source files differ on HEAD; HEAD is not the reference.
- Registered texts match their registered prefixes (protocol f84834c5, supplement cbab5b65) as git blobs; worktree
  copies are CRLF and hash differently, so the record hashes git blobs.

## Checklists

`grep -c "\- \[ \]"`: requirements.md 0, review.md 0.

## Analyze

0 critical, 0 high; 1 medium (FR-006/FR-007 had no explicit check task: T013 added by converge); 1 low (FR order).
