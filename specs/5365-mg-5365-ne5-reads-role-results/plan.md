# Implementation Plan: NE5' judges a real MG-1134 records folder rightly

**Branch**: `feat/mg-5365-ne5-role-results` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

NE5' gets its own reader for role-result answers, a record rule for check-built answers, the export's overlap rule as one step between rebuild and
comparison, and windows that know their track. A new test judges synthetic folders in MG-1134's form. The planted cases of MG-1149 aren't touched.

## Technical Context

**Language/Version**: C++20, standard library only; the test driver is a CMake script

**Primary Dependencies**: the oracle family's own JSON, SHA-256 and SMF readers (`tests/oracles/metric_family/json.*`, `tests/oracles/fileformat/*`)

**Storage**: reads a records folder; writes a report into a new folder, as before

**Testing**: CTest `ne5.role_results` (new), `ne5.lineage_receipts` and `ne5.independent_multiset` (unchanged)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: test tool (`tests/oracles/ne5`), not in the product

**Performance Goals**: none; a song has at most 64 windows and 100,000 notes

**Constraints**: no product header, link or code read (PROTOCOL.md); no change under `tests/oracles/ne5/q10/`

**Scale/Scope**: one new source file, four changed ones, one test script, one base folder and 22 small variants

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: the target already builds on all three platforms; nothing new is linked |
| II Offline core | Pass: product code isn't touched |
| IV MIDI correctness | Pass: an independent reader judges the exported file; bounds stay (nesting 32, notes, windows) |
| V Honest verification | Pass: hand-written expectations; no claim about a real folder |
| VI, VII No unsupported claims, provenance | Pass: the author's earlier reading of product code is stated in PROTOCOL.md |

After design: the same.

## Design

1. `q10_role_result.cpp` (new): finds the first JSON object in the answer, checks the format name, turns `patch.add` into notes, finds copied tool notes.
   Returns nothing when the text isn't a role result; the line reader then reads it as before.
2. `q10_records.cpp`, `q10.h`: read `key` of a window, `from_check` of an answer and `window` of a receipt. `windowOf` gets the role.
3. `q10_classify.cpp`: the record rule for `answer_source` `check`.
4. `q10_rebuild.cpp`: read the exported file first; collect the rebuilt notes in a list; for a role-result folder run the overlap step over them, the offline
   windows' notes and the exported notes of set-aside windows; run it over the merged notes too, so that a difference is still placed before or after
   the export; then compare as before.
5. `Register.cmake`: the new source in both lists, the new test. `.gitattributes`: the new fixtures are `-text`, because hashes are taken of their bytes.

## Project Structure

```text
specs/5365-mg-5365-ne5-reads-role-results/   spec, plan, research, data-model, contracts/, quickstart, tasks, checklists/
tests/oracles/ne5/
├── q10_role_result.cpp        new
├── q10_records.cpp, q10_classify.cpp, q10_rebuild.cpp, q10.h, Register.cmake, PROTOCOL.md
├── Q10RoleResults.cmake       new test driver
└── q10_role/                  new: base/, cases/<id>/ (only what differs from base), expected.txt, README.md
specs/1149-…/contracts/q10-input-records.md   field map
```

**Structure Decision**: a folder of its own for the new cases. `ne5.lineage_receipts` counts exactly 45 case folders and checks a hash list, and that must stay.

## Complexity Tracking

None.
