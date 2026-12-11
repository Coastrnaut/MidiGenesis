# Implementation Plan: One labelled history area

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1195-mg-1195-one-labelled-history-area`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1195-mg-1195-one-labelled-history-area/spec.md`

## Summary

Build the move table for the 685 files under `docs/lab/engineering/rounds/` (research R1), move every movable file
with `git mv` to `docs/lab/engineering/history/` keeping its path below `rounds/`, append each move to the path map,
repoint every live reader found by the reader search (R2), teach the dangling-reader check to resolve frozen
citations through the path map and register a planted-reader test (R3), and land the research-path reader repoints
only together with each research rename (R4). Research ruling §165 (R5) adds a broad stay set, a path map with
sha256 before and after, the `governance.history_path_map` citation test, and a reader-first commit order.

## Technical Context

**Language/Version**: Markdown and JSON records (moved, not edited); C++20 in `tools/ledger` and `tools/repo_check` for reader repoints and the check; CMake test registrations

**Primary Dependencies**: MG-1184 (inventory), MG-1186 (path map), MG-1053 (`governance.r8_docs_spec_absence_fixture`, `docs.links`), MG-1006 (`governance.r8_read_trace_fixture`), MG-1191 (named dated-plan list), MG-1194

**Storage**: `docs/lab/history-words/engineering-history-map.tsv` (append-only, with sha256 before and after);
`engineering-path-map.tsv` read only; `evidence/` of this spec folder

**Testing**: `ctest -N` names identical except the new `governance.history_dangling_reader_planted`,
`governance.history_path_map` and its planted fixture test; targeted `ledger_cpp.`, `evidence.`, `repo_check.`, `^(governance|docs)\.`; before/after `mg_ledger validate`, `evidence`, `owner-review`

**Target Platform**: Windows x64 of record; Linux and macOS read the same paths

**Project Type**: repository layout change with reader repoints

**Performance Goals**: N/A

**Constraints**: §165 stay set kept in place; map-aware readers committed before any move; no research/paper move;
blob hashes unchanged; registration list byte-identical; gated specs and `.autonomy/` never edited; holdout never touched; RP-234/237 reader repoints only in the same gated change as the rename

**Scale/Scope**: up to 685 moves, about 389 reader files, 64 research-path readers

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic | PASS | ledger and report outputs proven identical |
| V Test-first evidence | PASS | planted-reader test registered before the move |
| VII Provenance | PASS | bytes kept, path map records every move, frozen records untouched |

## Project Structure

```text
specs/1195-mg-1195-one-labelled-history-area/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/move-and-reader-rules.md
├── evidence/ (written at implement)
└── tasks.md

docs/lab/engineering/history/            (new: moved records + README.md)
docs/lab/engineering/rounds/README.md    (pointer README; unmovable files stay)
docs/lab/history-words/engineering-history-map.tsv
tools/ledger/*, tools/evidence/*, tools/repo_check/*, tests/**, scripts/**, cmake/*, src/** (reader repoints)
```

**Structure Decision**: one history folder for engineering; research keeps its own `docs/lab/history/` (RP-237).

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/move-and-reader-rules.md](contracts/move-and-reader-rules.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

| Item | Why | Simpler option rejected |
|---|---|---|
| Path-map resolution in the dangling-reader check | 647 of 685 files are cited by frozen records that may not be edited | leaving every cited file in place would move almost nothing |
