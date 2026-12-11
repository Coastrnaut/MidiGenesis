# Implementation Plan: Declared vs realised structure (RP-215)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Two research files now, outcome blind: the rule file `docs/lab/research-review-audit/after-t6/rp215-declared-realised-structure.md` (declared form from SECTION lines, the realised-event model, measures M1-M4 with formulas and tolerances, the planted T-pass and T-fail realised-bar tables and the E2E plan, the edge-case rules, and an empty report), and the scope file `docs/lab/research-review-audit/after-t6/rp215-scope.tsv` (4 dev fixtures with blob hashes now; MIDI-lane rows added by rule and committed before the run).

## Technical Context

**Language/Version**: none (Markdown, TSV); receipts with `git show`, `git log`, `sha256sum`, `grep`
**Primary Dependencies**: steer12-6-research-input.md rows 22 and 25; E03 and E65 entries (read only); tests/fixtures/album/*.mgl; MIDI lane index (after T6 only)
**Storage**: research files in the repository under `docs/lab/research-review-audit/after-t6/`
**Testing**: quickstart greps and counts; run-time checks are listed in the protocol and run after T6
**Target Platform**: Windows host of record for the later run; nothing runs now
**Project Type**: research protocol and report shell (doc-only)
**Performance Goals**: none now
**Constraints**: outcome blind; holdout pruned and never opened; no run folder, cells file, MidiGenesis-out content,
lane-log result field or rulings-2026-12-10.md read; no money, provider call, build, binary or token now; no commit (the
research lead commits); no edit to frozen, registered or lead-owned files
**Scale/Scope**: 4 dev songs now; MIDI-lane songs with kept plan and .mid after T6; 4 measures; 2 planted plans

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
specs/rp-215-declared-realised-structure/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/       protocol and report file(s) of this feature
```

**Structure Decision**: one new folder `docs/lab/research-review-audit/after-t6/` for the after-T6 research items, one file per feature (RP-215 adds a TSV
scope file), so fewer documents are created.

## Complexity Tracking

None.
