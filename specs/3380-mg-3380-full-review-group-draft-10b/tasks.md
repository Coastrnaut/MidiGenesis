# Tasks: Non-chord tones are classified by position and resolution (MG-3380)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/non-chord-classes.md](contracts/non-chord-classes.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(evaluation\.non_chord_class|evaluation\.chord_fit_span|evaluation\.chord_fit_segments|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "every non-chord tone flagged", "onset only", "suspension without resolution"; each is a patch file in
MidiGenesis-tmp/spec-handover (planted-3380-*.patch) and makes `evaluation.non_chord_class` fail. No switch in the code.
Golden that changes: tests/resources/generated/reference/cli/command-catalog.md (output schema). Unchanged:
tests/fixtures/r6_adherence/*.json and every MIDI byte.
Depends on MG-3375 (segments, `--segments`); build on its branch.

## Phase 1: Setup

- [X] T001 Read MG-3375's `spanChordFitSegments`/`addChordFitSegments` in src/analysis/chord_fit_span.cpp and find the onset reading's strong-beat rule in src/analysis (metric_song.cpp); it is file-local, so move it unchanged to src/analysis/metric_families.h (`detail::onStrongBeat`) so both use one copy; declare MG-2039's chord rules in src/analysis/chord_fit_rules.h. (reader tick00, 2026-12-24: src/analysis/metric_families.h:21, src/analysis/metric_song.cpp:259, src/analysis/chord_fit_rules.h)

## Phase 2: Foundational

- [X] T002 Create include/midigenesis/analysis/non_chord_class.h and src/analysis/non_chord_class.cpp (src/analysis is globbed, configure again): `classifyNonChordParts` with the previous and next note (Clarifications Q1), a step of 1 or 2 semitones, spec FR-002 in order, resolutions judged by the chord at the next note's onset, and a later part under the same pitch classes taking the class of the part before it; reasons as the plan's fixed texts; `flag` "advisory" for suspension, passing, neighbour, appoggiatura and "flagged" for unexplained. (reader tick00, 2026-12-24: include/midigenesis/analysis/non_chord_class.h, src/analysis/non_chord_class.cpp:110)

## Phase 3: User Story 1 - a suspension is explained, a wrong note is flagged (P1)

**Independent test**: SC-001, SC-002, SC-004.

- [X] T003 [US1] In `addChordFitSegments` add, for each segment with `chord_tone` false, `class`, `reason`, `resolves_to` ("for suspension and appoggiatura; absent otherwise"), `flag`; per track `non_chord` ("all five keys, zeros included"; null when no part of the track is under a chord) and `flagged`; text line ", flagged F"; output schemas in src/cli/studio/studio_adherence.cpp and src/mcp/tools/evaluation_tools.cpp. (reader tick00, 2026-12-24: src/analysis/chord_fit_span.cpp:98-104, :168-169, :210; src/cli/studio/studio_adherence.cpp:154; src/mcp/tools/evaluation_tools.cpp:1015; evaluation.chord_fit_segments Passed in gate 2)
- [X] T004 [US1] Create tests/core_standalone/non_chord_class_check.cpp with cases `suspension` (fixture A), `unexplained` (fixture B), `unresolved`, `edges`, `rewritten` and planted faults "onset only" and "suspension without resolution"; register `evaluation.non_chord_class` in tests/adherence.cmake beside `evaluation.chord_fit_span` (PASS_REGULAR_EXPRESSION "non_chord_class_check: OK", TIMEOUT 300); fixtures A and B through `studio adherence --segments` in tests/core_standalone/chord_fit_segments_check.cpp. (reader tick00, 2026-12-24: tests/core_standalone/non_chord_class_check.cpp:89-180, tests/adherence.cmake:42-46; evaluation.non_chord_class and evaluation.chord_fit_segments Passed in gate 2)

## Phase 4: User Story 2 - walking-bass passing tones are classified (P1)

**Independent test**: SC-003.

- [X] T005 [US2] Cases `walking`, `root_fifth`, `accented`, `neighbour`, `appoggiatura` in non_chord_class_check.cpp (fixtures from spec US2 and plan Tests); planted fault "every non-chord tone flagged"; the walking bass through the command in tests/core_standalone/chord_fit_segments_check.cpp. (reader tick00, 2026-12-24: tests/core_standalone/non_chord_class_check.cpp:117 bassLines, :129-146 approachedAndLeft; tests/core_standalone/chord_fit_segments_check.cpp:8; both Passed in gate 2)

## Phase 5: Polish

- [X] T006 Pages docs/cli/README.md (`adherence` row) and docs/mcp/README.md (`evaluate.adherence`): the classes, what is flagged, and the limit in tracks that play chords. (reader tick00, 2026-12-24: docs/cli/README.md:4707, docs/mcp/README.md:937)
- [X] T007 Regenerate tests/resources/generated/reference/cli/command-catalog.md and name it in the commit; confirm tests/fixtures/r6_adherence/*.json and MG-3375's `evaluation.chord_fit_span` cases are unchanged. (reader tick00, 2026-12-24: tests/resources/generated/reference/cli/command-catalog.md:5994; governance.r6_studio_catalog_docs, evaluation.chord_fit_span and core.r6_adherence_planted Passed in gate 2)
- [X] T008 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the three planted-fault lines. (reader PL, 2026-12-24: plant log spec-handover/MG-3380-plants-run-2026-12-24/planted-3380-every-flagged.log, planted-3380-onset-only.log, planted-3380-suspension-without-resolution.log; baseline-06cbc982.log 5 of 5 passed)

## Dependencies

MG-3375 → T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008. T004 and T005 are written before T002 and T003 pass them.
