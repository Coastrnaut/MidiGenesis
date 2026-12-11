# Implementation Plan: Quiet-window readiness check (RP-206, CR-23)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file, `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`: (1) a static per-driver table
built from the driver text only (sha256, marker paths, check position, pause wording) over a candidate driver list;
(2) the marker set and accepted pause wording per family; (3) a window table (one row per lane and driver) and the
start record, filled at window time from the lead's reports. Lead changes go to `handoff.md`.

## Technical Context

**Language/Version**: none (Markdown; `sha256sum`, `grep`, `date -r` for receipts)
**Primary Dependencies**: lead files in `C:/GIT/MidiGenesis-tmp/` (drivers, `cr23-pause-README.md`, `pause-lib.sh`,
`pause-test.sh`); b148 A2-3; steer.md 844e3741f §2; CLAUDE.md quiet-window rules
**Storage**: Markdown in the repository
**Testing**: quickstart greps reproduce the table
**Constraints**: outcome-blind; holdout pruned; no marker created or removed; no build, binary, token, ctest, send or
driver run; no lead-owned or frozen file edited; no commit
**Scale/Scope**: about 25 driver and helper scripts; one record, one handoff

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build, binary or provider call. Pass |
| V | Every row cites sha256 and a grep-able line. Pass |
| VI | "Candidate list" and "not ready" stated, not assumed away. Pass |
| Workflow | Research implements nothing in lane code; handoff note instead. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-206-quiet-window-readiness/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/lanes/quiet-window-readiness.md   # deliverable
```

**Structure Decision**: beside RP-204/205 lane records.

## Complexity Tracking

None.
