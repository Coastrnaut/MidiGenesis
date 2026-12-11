# Implementation Plan: scripts/ without rounds

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1193-mg-1193-scripts-without-rounds`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1193-mg-1193-scripts-without-rounds/spec.md`

## Summary

Find every pinned script first (research R1), then reword comments, docstrings and person-only help text in the other
files of `scripts/` by MG-1189's comment rules, keeping every string that reaches an output and every path or name
owned by another feature (R2). Prove the change is comment-only with a parsed-code comparison of every changed Python
file and with before/after dev-fixture outputs (R3). List kept lines; lower the ratchet.

## Technical Context

**Language/Version**: Python 3 run with `python -I` (experiment scripts), Markdown (`scripts/README.md`), JSON data files (not edited)

**Primary Dependencies**: MG-1184/MG-1185 (inventory, check, ratchet), MG-1189 (comment rules), MG-1083

**Storage**: none written except `evidence/` of this spec folder and the history-words ratchet

**Testing**: `ctest -N` identical; tests that run these scripts (`governance.r6_*`, `governance.r7_*`, `evidence.*` and the studio CLI suites that name `scripts/experiments`), `^(governance|docs)\.`; parsed-code comparison; before/after output hashes

**Target Platform**: Windows x64 of record

**Project Type**: scripts (experiment pipeline)

**Performance Goals**: N/A

**Constraints**: CLAUDE.md keeps this Python brief and readable; no code change; holdout never read; registration paths untouched

**Scale/Scope**: 65 files, about 496 lines with a round word

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic | PASS | identical outputs proven by captures and parsed-code comparison |
| V Test-first evidence | PASS | pins and captures recorded before edits |
| VI Honest quality | PASS | no result or record rewritten |
| VII Provenance | PASS | pinned and registered files keep their bytes |

## Project Structure

```text
specs/1193-mg-1193-scripts-without-rounds/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/comment-only-change.md
├── evidence/ (written at implement)
└── tasks.md

scripts/README.md
scripts/experiments/*.py, scripts/experiments/e*/   (comments, docstrings, person-only help)
scripts/experiments/theory_reference/               (pinned: untouched)
scripts/experiments/*.json                          (data: untouched)
docs/lab/history-words/engineering-ratchet.tsv
```

**Structure Decision**: no file moves or renames (no file name carries a round word).

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/comment-only-change.md](contracts/comment-only-change.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
