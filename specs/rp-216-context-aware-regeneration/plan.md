# Implementation Plan: Context-aware regeneration (RP-216)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp216-context-aware-regeneration.md` with fixtures (4 album dev fixtures, blob hashes), 24 regions, seeds 7201..7205, arms A and B, measures P1-P3, D_lock and S1-S3 with formulas and directions, planted clean and broken joins, the paired descriptive analysis, failure classes, a binding-note slot for the MG-1061/1062 command names, and an empty report. The run waits for T6 and MG-1061/1062.

## Technical Context

**Language/Version**: none (Markdown, TSV); receipts with `git show`, `git log`, `sha256sum`, `grep`
**Primary Dependencies**: steer12-opp-10-18.md OPP-11; steer12-6-research-input.md row 18; steer12-research-input.md OPP-11 row; MG-1061/1062 (declared context, join diagnostics), MG-1102 (D_lock); tests/fixtures/album/*.mgl
**Storage**: research files in the repository under `docs/lab/research-review-audit/after-t6/`
**Testing**: quickstart greps and counts; run-time checks are listed in the protocol and run after T6
**Target Platform**: Windows host of record for the later run; nothing runs now
**Project Type**: research protocol and report shell (doc-only)
**Performance Goals**: none now
**Constraints**: outcome blind; holdout pruned and never opened; no run folder, cells file, MidiGenesis-out content,
lane-log result field or rulings-2026-12-10.md read; no money, provider call, build, binary or token now; no commit (the
research lead commits); no edit to frozen, registered or lead-owned files
**Scale/Scope**: 24 regions x 5 seeds = 120 pairs; 4 primary + 3 secondary measures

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
specs/rp-216-context-aware-regeneration/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/       protocol and report file(s) of this feature
```

**Structure Decision**: one new folder `docs/lab/research-review-audit/after-t6/` for the after-T6 research items, one file per feature (RP-215 adds a TSV
scope file), so fewer documents are created.

## Complexity Tracking

None.
