# Implementation Plan: Round 6 plan paths to the flat experiments folder (RP-182)

**Branch**: `research/paper` (no feature branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-182-experiments-paths/spec.md`

## Summary

Map every `scripts/r6` path named in research-owned files to the flat `scripts/experiments` layout of main 4a585afd5
(research.md D1, table in `docs/lab/round6/experiments-path-map.md`), rewrite the Round 6 plan generator sources with
that map outside frozen experiment entry text, dedupe file lists, regenerate the plan, add a dated preamble note for
frozen entries, switch the two eng-support lines, and check entry hashes, the validator and determinism.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`) for the existing research generator; Markdown and JSON.
**Primary Dependencies**: none beyond the generator (`docs/lab/round6/tools/build_proposal.py`, `validate_round6.py`).
**Storage**: files in the repository; one-off rewrite helper in gitignored `out/rp182/`.
**Testing**: `validate_round6.py` (0 errors), entry-hash comparison before/after, double regeneration byte comparison,
a grep for `scripts/r6/` outside frozen entries and dated records.
**Target Platform**: Windows research worktree.
**Project Type**: documentation / plan generator.
**Performance Goals**: n/a.
**Constraints**: no change to frozen entry text (42 hashes); no new repository Python tooling (owner C++-first rule): the
rewrite helper stays in `out/`; no edits to engineering-owned files; at most three new flat modules proposed.
**Scale/Scope**: about 87 distinct old paths; about 25 generator source files; four generated outputs.

## Constitution Check

- Research never implements product changes: met (plan text and research tools only; no src/, CMake, tests or MG ids).
- C++-first tooling (owner 2026-12-04): met; no new repository Python file; the one-off rewrite helper is in `out/`.
- Preserve historical records and evidence: met by FR-004 and FR-007 (frozen entries and dated records unchanged).
- No attribution, no destructive git, commit per task: met by the task plan.

Post-design re-check: unchanged, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-182-experiments-paths/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/path-map.md
└── checklists/requirements.md, checklists/review.md
```

### Files touched

```text
docs/lab/round6/experiments-path-map.md        (new: the mapping table)
docs/lab/round6/tools/*.py, tools/blocks/*.py  (paths rewritten outside frozen entry text; file-list dedupe)
docs/lab/round6/prompts.md, ledger-proposal.json, round6-plan.md, experiments-r6.md (regenerated; entries unchanged)
docs/lab/eng-support/cli-scriptability.md, docs/lab/eng-support/tools/rp169_report.py (two lines)
out/rp182/                                      (gitignored helper and before/after hashes)
```

**Structure Decision**: rewrite the generator sources once (so the sources read the new names) instead of mapping at
render time; the map lives in the Markdown table, which the one-off helper reads, so no new repository Python is added.

## Complexity Tracking

None.
