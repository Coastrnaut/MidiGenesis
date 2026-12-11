# Implementation Plan: Metamorphic residue (RP-213)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md` with the twelve residue relations and the negative control (id, transform, component rule, expectation, planted pass input, planted violating control, E41 difference), the expectation table by component class, case counts and detectable rate, the component-enumeration rule, and an empty failure report. After T6 a scoped brief runs it offline on a copied released `studio`; only the Report part of the file is filled.

## Technical Context

**Language/Version**: none (Markdown, TSV); receipts with `git show`, `git log`, `sha256sum`, `grep`
**Primary Dependencies**: E41 entry in docs/lab/round6/experiments-r6.md (read only); tests/fixtures/album/*.mgl (blob hashes); steer12-6-research-input.md row 10
**Storage**: research files in the repository under `docs/lab/research-review-audit/after-t6/`
**Testing**: quickstart greps and counts; run-time checks are listed in the protocol and run after T6
**Target Platform**: Windows host of record for the later run; nothing runs now
**Project Type**: research protocol and report shell (doc-only)
**Performance Goals**: none now
**Constraints**: outcome blind; holdout pruned and never opened; no run folder, cells file, MidiGenesis-out content,
lane-log result field or rulings-2026-12-10.md read; no money, provider call, build, binary or token now; no commit (the
research lead commits); no edit to frozen, registered or lead-owned files
**Scale/Scope**: 12 relations + 1 control; 4 fixtures x 3 seeds + 200 generated cases per relation and component class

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
specs/rp-213-metamorphic-residue/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/       protocol and report file(s) of this feature
```

**Structure Decision**: one new folder `docs/lab/research-review-audit/after-t6/` for the after-T6 research items, one file per feature (RP-215 adds a TSV
scope file), so fewer documents are created.

## Complexity Tracking

None.
