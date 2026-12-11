# Implementation Plan: T1 and T2 reports from released files (RP-210)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Two research files. (1) `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`, written and hashed now:
per-study rule tables (each rule with its source), the operational-event classification, the release-file trace rule,
the RT list and the analysis code (the RP-208 Newcombe function for T1; a block bootstrap for T2), checked on synthetic
inputs only. (2) `docs/lab/research-review-audit/lanes/t1-t2-reports.md`: two report shells with lane labels, release-
file tables and empty figure slots that name their source file and field, filled after T6, then the RT section. Lead
asks go to `handoff.md`.

## Technical Context

**Language/Version**: Markdown; analysis code in the plan file, run with `python -I` on scratch copies (standard library)
**Primary Dependencies**: midi-lane-studies-protocol.md (9c4900dd…, §1-§3, A1-A8); b4 Part 0 and Part 2 (fc202eee4);
t2-order.txt (7438a6cc…); RP-208 record (Newcombe function); T6 release record (later); lead's T2 field map (later)
**Storage**: Markdown in the repository
**Testing**: synthetic checks of the code (RP-208 goldens at z = 1.959964 and a 90% T1-shaped toy table; a planted
T2 table with a known effect); quickstart greps for labels and slot sources
**Constraints**: outcome-blind until T6 (no run file, result value, existing T1 values or rulings file); holdout
pruned; no build, binary, token, ctest, send or driver run; no edit to frozen or registered files; no commit
**Scale/Scope**: T1 up to 60 pairs (120 cells); T2 24 blocks (96 songs); two files and one handoff

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build, binary or provider call; offline arithmetic only. Pass |
| V | Plan and code hashed before outcome; every figure traced to a released sha256. Pass |
| VI | "Not evidence" labels, no pooling, no quality or listening claim, every exclusion reported. Pass |
| VII | Briefs and songs are not copied into the repo; only paths and hashes. Pass |
| Workflow | Research changes no product or lane code; lead facts by handoff. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-210-t1-t2-reports/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md   # pre-registered plan + code (now)
docs/lab/research-review-audit/lanes/t1-t2-reports.md         # report shells (now), filled after T6
```

**Structure Decision**: beside the other lane records (RP-204..207); the plan is a separate file so its sha256 can be
fixed before the reports change.

## Complexity Tracking

None.
