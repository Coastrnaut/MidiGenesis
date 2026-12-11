# Implementation Plan: Exploratory lane closeout reports (RP-207)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Two research files now, outcome blind: (1) `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, the report
shells for the frozen ring (RR-1..RR-5, T1b L1-L6, P3), T1b L2 (b134 §6), O, P5 and P2, each copied from b134
(f9c846471, blob sha256 d2da9809...) with the label, status "open" and its placeholder count; (2)
`docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`, the fixed P1 field list. After each lane ends, its
section is filled from the lead's process facts with one citation per value. Lead asks go to `handoff.md`.

## Technical Context

**Language/Version**: none (Markdown); receipts with `git show`, `sha256sum`, `awk` placeholder count
**Primary Dependencies**: b134 (f9c846471); t1b-protocol.md; rr-replication-protocol.md; surplus-options/p1..p4;
steer.md 844e3741f §3; the lead's ENDED references and process facts
**Storage**: Markdown in the repository
**Testing**: quickstart placeholder counts and label greps
**Constraints**: outcome blind; holdout pruned; no lane log, cells file, run folder, rulings-2026-12-10.md read; no
money, provider call, build or token; no commit; no edit to lead-owned or frozen files; no musical metric
**Scale/Scope**: 5 lane sections plus per-line instances of the frozen-ring table; one field list

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build, binary or provider call. Pass |
| V | Each filled value cites a lead fact. Pass |
| VI | Label "exploratory, not evidence"; forbidden wording kept out; no pooled numbers. Pass |
| Workflow | Research implements nothing in lane code. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-207-exploratory-lane-closeout-reports/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/lanes/exploratory-closeouts.md      # shells now, filled per lane
docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md  # fixed P1 field list
```

**Structure Decision**: beside the RP-204..206 lane records.

## Complexity Tracking

None.
