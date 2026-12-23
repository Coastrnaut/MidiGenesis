# Tasks: Non-chord tones are classified by position and resolution (MG-3380)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/non-chord-classes.md](contracts/non-chord-classes.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(evaluation\.non_chord_class|evaluation\.chord_fit_span|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "every non-chord tone flagged", "onset only", "suspension without resolution"; each makes
`evaluation.non_chord_class` fail.
Golden that changes: tests/resources/generated/reference/cli/command-catalog.md (output schema). Unchanged:
tests/fixtures/r6_adherence/*.json and every MIDI byte.
Depends on MG-3375 (segments, `--segments`); build on its branch.

## Phase 1: Setup

- [ ] T001 Read MG-3375's `spanChordFitSegments`/`addChordFitSegments` in src/analysis/chord_fit_span.cpp and find the onset reading's strong-beat rule in src/analysis (metric_song.cpp); if it is file-local, move it unchanged to src/analysis/metric_families.h so both use one copy.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/analysis/non_chord_class.h and src/analysis/non_chord_class.cpp (add to the mg_core source list): `previousNote`/`nextNote` (Clarifications Q1), `isStep` (1 or 2 semitones), and `classify` applying spec FR-002 in order; reasons as the plan's fixed texts; `flag` "advisory" for suspension, passing, neighbour, appoggiatura and "flagged" for unexplained.

## Phase 3: User Story 1 - a suspension is explained, a wrong note is flagged (P1)

**Independent test**: SC-001, SC-002, SC-004.

- [ ] T003 [US1] In `addChordFitSegments` add, for each segment with `chord_tone` false, `class`, `reason`, `resolves_to` ("for suspension and appoggiatura; absent otherwise"), `flag`; per track `non_chord` ("all five keys, zeros included") and `flagged`; text line ", flagged F"; output schemas in src/cli/studio/studio_adherence.cpp and src/mcp/tools/evaluation_tools.cpp.
- [ ] T004 [US1] Create tests/core_standalone/non_chord_class_check.cpp with cases `suspension` (fixture A), `unexplained` (fixture B), `unresolved`, `edges` and planted faults "onset only" and "suspension without resolution"; register `evaluation.non_chord_class` in tests/adherence.cmake beside `evaluation.chord_fit_span` (PASS_REGULAR_EXPRESSION "non_chord_class_check: OK", TIMEOUT 300).

## Phase 4: User Story 2 - walking-bass passing tones are classified (P1)

**Independent test**: SC-003.

- [ ] T005 [US2] Cases `walking`, `root_fifth`, `accented`, `neighbour`, `appoggiatura` in non_chord_class_check.cpp (fixtures from spec US2 and plan Tests); planted fault "every non-chord tone flagged".

## Phase 5: Polish

- [ ] T006 Regenerate tests/resources/generated/reference/cli/command-catalog.md and name it in the commit; confirm tests/fixtures/r6_adherence/*.json and MG-3375's `evaluation.chord_fit_span` cases are unchanged.
- [ ] T007 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the three planted-fault lines.

## Dependencies

MG-3375 → T001 → T002 → T003 → T004 → T005 → T006 → T007.
