# Implementation Plan: Plain identifiers in include/ and the Qt-free core

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1189-mg-1189-plain-identifiers-in-include-and-qt-free`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1189-mg-1189-plain-identifiers-in-include-and-qt-free/spec.md`

## Summary

Research R1 finds no C++ identifier in the area whose name carries a round word except the rounding helpers
`pyRound6`/`round6` (other meaning, kept). The work is therefore: reword history comments in `include/` and the seven
core folders (drop "Round N" next to feature ids and redundant round-prefixed plan ids), add the rounding phrases to
the other-meaning list, list every kept line (persisted or generated-output strings, test names, dated record paths,
lone plan ids) in `evidence/kept-lines.tsv`, and lower the touched ratchet rows. No persisted key changes, so no
migration is needed; the old-project load tests and every golden and frozen-output test are the proof.

## Technical Context

**Language/Version**: C++20 comments and string literals in headers and core sources; no logic change

**Primary Dependencies**: MG-1184 inventory, word lists and other-meaning list; MG-1185 check and ratchet; MG-1029 module units (unchanged)

**Storage**: `docs/lab/history-words/engineering-other-meanings.txt` (rounding phrases added), `engineering-ratchet.tsv` (`include` and `src` rows lowered)

**Testing**: Release build (warning-free as before), `ctest -N` lists identical, targeted core, CLI and governance tests, golden and frozen-output tests, old-project load tests, `governance.qt_free_core`

**Target Platform**: Windows x64 of record; Linux and macOS CI build the same sources

**Project Type**: wording cleanup in a C++ library

**Performance Goals**: N/A (no logic change)

**Constraints**: object behaviour and all written bytes unchanged; Qt-free core; no edit to registration paths, gated specs or dated records

**Scale/Scope**: about 248 header lines in 164 files and 167 source lines in 65 files before the kept lines are taken out (spec Input)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Qt-free, deterministic core | PASS | comments and literals only; no include or link added |
| II Deterministic | PASS | generated and persisted strings kept byte for byte |
| V Test-first evidence | PASS | test list and kept-lines list captured before edits |
| VII Provenance | PASS | feature ids kept in every reworded comment |

## Project Structure

```text
specs/1189-mg-1189-plain-identifiers-in-include-and-qt-free/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/comment-rules.md
├── evidence/ (written at implement)
└── tasks.md

include/midigenesis/**.h                       (comments)
src/{core,midi,theory,generators,analysis,evolution,export}/**  (comments)
docs/lab/history-words/engineering-other-meanings.txt, engineering-ratchet.tsv
```

**Structure Decision**: no file moves; edits in place.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/comment-rules.md](contracts/comment-rules.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
