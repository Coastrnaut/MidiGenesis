# Implementation Plan: N1, N3, N5 (RP-217)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp217-n1-n3-n5.md` with three sections, N1 (MIDI-lane defect loop), N3 (failure replay corpus) and N5 (one-repair denominator), each naming its source doc and line, inputs by rule, unit, denominator rows, outcomes, the fixed stage or class rule, strata, exclusions, run-log path slot and empty report. One commit sha covers all three; each runs after T6 (N1 also after the MIDI lane closes).

## Technical Context

**Language/Version**: none (Markdown, TSV); receipts with `git show`, `git log`, `sha256sum`, `grep`
**Primary Dependencies**: steer12-new-idea-proposals.md (N1 l.21, N3 l.135, N5 l.221, rev b l.252-306); steer12-6-research-input.md rows 12 and 14, order l.135-137; RP-210 (T1/T2 reports)
**Storage**: research files in the repository under `docs/lab/research-review-audit/after-t6/`
**Testing**: quickstart greps and counts; run-time checks are listed in the protocol and run after T6
**Target Platform**: Windows host of record for the later run; nothing runs now
**Project Type**: research protocol and report shell (doc-only)
**Performance Goals**: none now
**Constraints**: outcome blind; holdout pruned and never opened; no run folder, cells file, MidiGenesis-out content,
lane-log result field or rulings-2026-12-10.md read; no money, provider call, build, binary or token now; no commit (the
research lead commits); no edit to frozen, registered or lead-owned files
**Scale/Scope**: 3 protocols; units = MIDI-lane songs (N1), failed/refused/truncated cells (N3), RC1 bench cells (N5)

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary now; the later run is offline on a copied released binary. Pass |
| III | No provider call; 0 USD. Pass |
| V | Protocol fixed and committed before any run; every unit counted. Pass |
| VI | No quality claim; strata not pooled; failures listed. Pass |
| VII | Inputs are repository fixtures by hash; no holdout or private path. Pass |
| Workflow | Research changes no product code, tests, CMake or scripts. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-217-n1-n3-n5/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/       protocol and report file(s) of this feature
```

**Structure Decision**: one new folder `docs/lab/research-review-audit/after-t6/` for the after-T6 research items, one file per feature (RP-215 adds a TSV
scope file), so fewer documents are created.

## Complexity Tracking

None.
