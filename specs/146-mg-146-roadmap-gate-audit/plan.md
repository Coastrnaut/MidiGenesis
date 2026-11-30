# Implementation Plan: MG-146 Roadmap gate audit

**Branch**: `main` (spec dir `146-mg-146-roadmap-gate-audit`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/ledger.py validate` gains round-2 rules, applied to MG-137..MG-301:

- **Manifest traceability**: every check must equal a step of a recorded manifest. The run id, name, command, exit code, log path and hash must all match. The manifest must exist, its `source_revision` must equal the feature's, and its `worktree_dirty` must be false.
- **Stale spec or plan**: `git log <rev>..HEAD -- spec.md plan.md` must be empty.
- **Spec completeness**: `spec.md`, `plan.md`, `tasks.md` and `checklists/requirements.md` all exist. No `- [ ]` remains in `tasks.md` or `checklists/*.md`, and no `[NEEDS CLARIFICATION` remains in `spec.md`.
- **Dependencies, for all features**: each one must be a known, earlier ID, and the set must equal `parse_spec()`.
- **Blocked real-validation**: a sub-gate in the blocked state needs a non-empty note.

A new `owner-review [--write|--check]` command renders `docs/round2-owner-review.md` from the ledger. CTest `governance.owner_review` runs the `--check` form. The seeded-defect tests go in `tests/scripts/test_ledger.py`.

Because `ledger.py` is run with `python -I`, the tests set `MG_LEDGER_PATH`. Spec paths and evidence paths resolve relative to the repository root, but an absolute path is honoured, so tests can point at scratch directories.

## Technical Context

**Language/Version**: Python 3.12 stdlib (`python -I`)

**Primary Dependencies**: git CLI (already used)

**Storage**: `.autonomy/ledger.json`, `docs/round2-owner-review.md`

**Testing**: unittest via CTest (`governance.ledger_validator`, `governance.owner_review`)

**Target Platform**: Windows 11 x64

**Project Type**: governance tooling

**Performance Goals**: validate < 20 s on 301 features (git calls per passing round-2 feature)

**Constraints**: historical rules unchanged for MG-001..MG-136; no rule weakened to make the ledger pass

**Scale/Scope**: ~200 lines added

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| VI Honest claims | fabricated/stale passes rejected; repairs documented | PASS |
| V Test-first | seeded defects before rules | PASS (planned) |
| History preservation | round-1 rules untouched | PASS |

Post-design re-check: PASS.

## Project Structure

```text
scripts/ledger.py, tests/scripts/test_ledger.py, tests/CMakeLists.txt, docs/round2-owner-review.md
specs/138-*/tasks.md, specs/222-*/tasks.md (bookkeeping ticks with notes)
```

**Structure Decision**: extend the existing validator instead of adding a parallel tool, so that `ledger.py set` refuses the same defects.

## Complexity Tracking

No violations.
