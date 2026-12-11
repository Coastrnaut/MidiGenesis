# Implementation Plan: Seed sensitivity (RP-214)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp214-seed-sensitivity.md` with the seed list (7101..7110), the spread statistic (per-plan sample SD across seeds; per stratum median, 90th percentile nearest rank, count of zero-spread plans), the 12 metrics, the strata and plan-scope rule, the run steps, and empty report tables per stratum. After T6 (and the MIDI lane close) a scoped brief recompiles each fixed plan offline at each seed with its stratum binary and fills the tables.

## Technical Context

**Language/Version**: none (Markdown, TSV); receipts with `git show`, `git log`, `sha256sum`, `grep`
**Primary Dependencies**: E09 entry in experiments-r6.md (read only); steer12-6-research-input.md §5 step 4 and §2 item 6; tests/fixtures/album/*.mgl; the MIDI lane index (after T6 only)
**Storage**: research files in the repository under `docs/lab/research-review-audit/after-t6/`
**Testing**: quickstart greps and counts; run-time checks are listed in the protocol and run after T6
**Target Platform**: Windows host of record for the later run; nothing runs now
**Project Type**: research protocol and report shell (doc-only)
**Performance Goals**: none now
**Constraints**: outcome blind; holdout pruned and never opened; no run folder, cells file, MidiGenesis-out content,
lane-log result field or rulings-2026-12-10.md read; no money, provider call, build, binary or token now; no commit (the
research lead commits); no edit to frozen, registered or lead-owned files
**Scale/Scope**: 3 strata x 12 metrics; dev stratum 4 plans x 10 seeds; MIDI-lane strata = plans with kept .mgl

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
specs/rp-214-seed-sensitivity/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/       protocol and report file(s) of this feature
```

**Structure Decision**: one new folder `docs/lab/research-review-audit/after-t6/` for the after-T6 research items, one file per feature (RP-215 adds a TSV
scope file), so fewer documents are created.

## Complexity Tracking

None.
