# Implementation Plan: `reproduce` names a missing engine

**Branch**: `feat/g17-audit-faults-2` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5329-mg-5329-reproduce-names-missing-engine/spec.md`

## Summary

`reproduce` no longer asks the mark "deterministic" first. It asks the engine names: an AI or mock engine, then the request, then
engines that this program does not have. Only what is left asks the mark. The export stays as it is.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: unchanged; `generation_settings.json` is only read

**Testing**: CTest: `request_fields_check` (in `mg_core_tests`) and the script `tests/cli/reproduce_answers.cmake`

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: C++ library with a command line

**Performance Goals**: none; one lookup per track

**Constraints**: `mg_core` stays Qt-free; no golden song, stored hash or export field changes; exit codes stay

**Scale/Scope**: one source file, two test files, one guide paragraph

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | No platform code. |
| II Offline, deterministic core | The change is in the Qt-free core and gives the same answer for the same file. |
| III Safe optional integrations | No provider, no network, no spend. |
| IV Verified MIDI | A song that can be made again is compared as before. |
| V Honest verification | Tests first; they are red on the test commit. |
| VI No unsupported claims | The change removes a false statement. |
| VII Privacy and licence | Engine names from a file are cut and cleaned before they are printed. |

No violation, before and after the design.

## Design by FR

- **FR-002**: `reproduce` in `src/export/package.cpp` looks at every engine name; `neural:`, `llm:` and names with `mock` (the rule of
  the export) give the old sentence.
- **FR-003**: then a file without `request` gives the sentence that was there and never came.
- **FR-001, FR-004, FR-005**: then the names in `engines` and in `missingAssets` that are neither `import` nor in the catalogue are
  collected, each once. `missingAssets` is needed because `engines` holds one entry per track name, so two tracks of one name share it.
  A helper makes the sentence, with `text::oneLine` and `text::cutBetweenLetters` for each name.
- **FR-004**: a file marked "not deterministic" that lists missing engines, all of which this program has, goes on to the comparison. A
  file with that mark and none of the reasons keeps the old sentence.
- **FR-006**: `ReproCheck` keeps its fields; `missingAssets` now holds the names this program does not have. Only the command and tests
  read the result.
- **FR-007**: `docs/cli/README.md`, the paragraph about the two levels.

## Project Structure

### Documentation (this feature)

```text
specs/5329-mg-5329-reproduce-names-missing-engine/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/reproduce-answers.md
└── checklists/requirements.md, checklists/answers.md
```

### Source Code (repository root)

```text
src/export/package.cpp                             reproduce and one helper
tests/core_standalone/request_fields_check.cpp     every reason, word for word
tests/cli/reproduce_answers.cmake                  the same through the real program
docs/cli/README.md                                 reasons for exit 5
```

**Structure Decision**: both existing tests are extended, so no registration changes.

## Notes

`mg_ledger bind` was not run: this branch may not build, so there is no `mg_ledger`. The ledger entry already names this folder.

## Complexity Tracking

None.
