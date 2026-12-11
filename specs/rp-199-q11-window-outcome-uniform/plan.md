# Implementation Plan: Q11 window outcome, uniform or prospective (RP-199)

**Branch**: `research/paper` (worktree) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-199-q11-window-outcome-uniform/spec.md`

## Summary

Write three files in `docs/lab/research-review-audit/agents-1210b/q9-q11/`: `q11-rule.md` (required windows, window
outcome values, the linkage test, Q11 under variant A, variant B and its Q1/Q10 consequence), `q11-cases.md` (planted
zero-send fixtures with expected window outcome, Q11 under A and the B consequence) and `q11-variant-record.md` (two
branches, exposure field, refusal conditions). Hash rule and cases; hand them to MG-1134 as input files; give the
design writer the rule hash to place before H1. Fixture report, hash placement in the design and RT PASS are blocked.

## Technical Context

**Language/Version**: Markdown only; sha256 with `sha256sum`.
**Primary Dependencies**: b98 part 4 §3, b108 §Q11, b76 r19-07 Q11 row, b103 part 2 §4.1/§4.3, design v6.5 §6, §10,
§11 and glossary (read only).
**Storage**: tracked Markdown in the shared q9-q11 folder and this spec folder.
**Testing**: grep counts, sha256 re-hash, a scripted check that every negative has Q11 = 0 and every positive 1.
**Target Platform**: Windows 11 research worktree.
**Project Type**: research documentation (rule text and expected values).
**Performance Goals**: none.
**Constraints**: as RP-197 and RP-198.
**Scale/Scope**: about 25 fixtures.

## Constitution Check

- I-IV: no product change. PASS
- V: expected values before any oracle run; receipts close only with committed artifacts and a non-writer PASS. PASS
- VI: no per-song endpoint switching; B only prospectively by the owner. PASS
- VII: no external data. PASS
- Workflow: full Spec Kit flow. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-199-q11-window-outcome-uniform/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/q11-input-files.md
├── checklists/requirements.md, checklists/review.md
├── tasks.md, handoff-engineering.md, status.md

docs/lab/research-review-audit/agents-1210b/q9-q11/
├── q11-rule.md             (hashed)
├── q11-cases.md            (hashed)
└── q11-variant-record.md   (template)
```

**Structure Decision**: same shared folder as RP-197 and RP-198.

## Complexity Tracking

None.
