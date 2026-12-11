# Implementation Plan: Rename round fixture folders

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1187-mg-1187-rename-round-fixture-folders`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1187-mg-1187-rename-round-fixture-folders/spec.md`

## Summary

Classify every round-named fixture folder under `tests/fixtures/` as `pinned` or `move` (table in research.md R1).
`tests/fixtures/r6` is pinned (registration path, its own hash manifest, frozen experiment readers) and stays
untouched, named in a new fixture index `tests/fixtures/README.md`. The eleven sub-folders of `r7`, `r8` and `round5`
and the eight other round-named entries directly under `tests/fixtures/` move with `git mv` to purpose names, one
move-only commit per old top folder, then one commit repoints every live reader (test CMake and code, tools, scripts,
live engineering docs, pins-manifest path rules). Rows go to the shared path map, the `tests` ratchet row is lowered.
No content hash, test name or recorded file changes.

## Technical Context

**Language/Version**: file moves plus reader edits in CMake, C++ test code, Python experiment scripts and Markdown (no product code)

**Primary Dependencies**: MG-1184 inventory and word lists, MG-1185 check and ratchet, MG-1035 fixture layout (names follow it where one fits)

**Storage**: `docs/lab/history-words/engineering-path-map.tsv` (append-only), `engineering-allow-list.tsv` (one row for `tests/fixtures/r6`), `engineering-ratchet.tsv` (`tests` row lowered)

**Testing**: `ctest -N` name lists before and after (identical); content hash lists of moved and pinned files (identical); targeted tests of every area with a changed reader; `governance.no_round_wording`; `mg_ledger validate` and `registration-unchanged`

**Target Platform**: Windows x64 of record; Linux and macOS CI read the same paths

**Project Type**: repository rename

**Performance Goals**: N/A

**Constraints**: registration paths, the ledger, gated spec folders, dated docs/lab records and research-owned docs untouched; holdout paths pruned from every walk; `tests/fixtures/r6` unchanged byte for byte

**Scale/Scope**: 264 moved files in 19 entries (398 in the four folders minus 173 pinned in r6 = 225, plus 39 in the eight siblings); about 70 reader files (research R2)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic | PASS | content hashes and test list identical before and after |
| V Test-first evidence | PASS | before lists captured in `evidence/` ahead of the first move |
| VII Provenance | PASS | old paths resolve through the append-only map; registration and records untouched |
| Qt-free core | PASS | no src/ change |

## Project Structure

```text
specs/1187-mg-1187-rename-round-fixture-folders/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/fixture-moves.md
├── evidence/ (before and after lists, written at implement)
└── tasks.md

tests/fixtures/<19 purpose-named entries>     (moved)
tests/fixtures/r6/                            (pinned, untouched)
tests/fixtures/README.md                      (new fixture index with the pinned-folder line)
tests/**, tools/evidence, tools/repo_check, scripts/experiments (live readers repointed)
tests/fixtures/pins-manifest.json             (path rules only; hash values untouched)
docs/lab/history-words/engineering-{path-map,allow-list,ratchet}.tsv
```

**Structure Decision**: moved entries sit directly under `tests/fixtures/` with purpose names (research R1).

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/fixture-moves.md](contracts/fixture-moves.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
