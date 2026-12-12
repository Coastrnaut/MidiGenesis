# Tasks: Inspector findings and opt-in findings JSON (MG-1055)

**Input**: `specs/1055-mg-1055-inspector-findings/` (plan, spec, research, data-model, contracts/inspector-findings.md, quickstart)

**Tests**: requested (SC-001..SC-005); each story's cases are written before its code.

**Start rule**: implementation starts after MG-1054 is implemented on this branch and the lead reports MG-1038 done
(its branch merged here first). Builds/tests only through the token wrappers; targeted tests only.

## Phase 1: Setup

- [X] T001 Confirm MG-1054 implement commit and the MG-1038 merge are on the branch; record both SHAs in the implement commit (no file change)
- [X] T002 Create `tests/core_standalone/inspector_findings_check.cpp` dispatching on `hanging`, `silent`, `clash`, `selection`, printing `inspector_findings_check: OK`

## Phase 2: Foundational

- [X] T003 Create `tests/inspector_findings.cmake` (`mg_test_program(mg_core_tests inspector_findings_check core_standalone/inspector_findings_check.cpp)`, link `mg_core` (src/shell is part of mg_core, as `tests/shell.cmake` shows), `add_test(NAME core.inspector_findings ...)`, PASS_REGULAR_EXPRESSION `inspector_findings_check: OK`); include from `tests/CMakeLists.txt`
- [X] T004 Declare `inspectorFindings(const Composition&, const midi::ImportReport*)` and `findingsForSelection(...)` in `include/midigenesis/shell/inspector.h`; `inspect()` unchanged

## Phase 3: US1 - Hanging note is a located hard issue (P1)

- [X] T005 [US1] Write the `hanging` cases: SMF with a dangling note-on imported through `midi::importSmf` gives one hard `note.hanging` located at the closed note (track, tick, note id, end = track last tick) with repair preview `{note_id, proposed_end, rule}` (proposed end = next onset of the same pitch in the track, else start + one beat; song unchanged); no match → track + tick without note id; null report → one `not_estimable` song-wide; compare JSON to golden `tests/fixtures/inspector_findings/hanging_note.findings.json`
- [X] T006 [US1] Implement the hanging-note check in `src/shell/inspector.cpp` (match `import.dangling_note_on` warnings by track and tick, no edit of `src/midi/smf.cpp`)
- [X] T007 [US1] Create the golden `tests/fixtures/inspector_findings/hanging_note.findings.json` from the reviewed output (hand-checked fields listed in the commit)

## Phase 4: US2 - Intentionally empty section (P1)

- [X] T008 [US2] Write the `silent` cases: section declared `silent` without notes → no finding; a role required but absent in a non-silent section → hard `form.required_role_missing` (MG-1054 rule reused, no new code path)
- [X] T009 [US2] Reuse MG-1054's form check results when a brief is supplied (no duplicate rule): the brief checks and `inspectorFindings` are combined at the CLI (`src/cli/adherence_cli.cpp`, `src/cli/studio_adherence.cpp`), not inside `src/shell/inspector.cpp` (wording aligned with the code, research rulings 2026-12-10 section 21, a7 D3)

## Phase 5: US3 - Register clash, advisory (P2)

- [X] T010 [US3] Write the `clash` cases: two pitched tracks overlapping by >= 7 semitones (min(hiA,hiB) - max(loA,loB)) and co-sounding >= 25% of the section → advisory `register.clash` with overlap and share as evidence; 6-semitone overlap → none; drums excluded; song without sections uses [0, last note end)
- [X] T011 [US3] Implement the clash check in `src/shell/inspector.cpp`

## Phase 6: US4 - Findings on demand (P2)

- [X] T012 [US4] Extend `tests/scripts/adherence_cli_check.cpp` (cli.adherence): `--findings` adds a `findings` member with schema `midigenesis.findings/1`; without the flag output byte-identical to before; exit 0 with hard findings; repeated flag refused (exit 2) (wording aligned with spec Edge Cases and the code, research rulings 2026-12-10 section 21, a7 D2)
- [X] T013 [US4] Add `--findings` to `src/cli/adherence_cli.cpp` and the boolean param `findings` to `src/cli/studio_adherence.cpp` (params schema `{"type":"boolean"}`, output schema optional `findings`); without `--brief` only inspector checks
- [X] T014 [US4] Extend `tests/cli/studio/adherence/r6_studio_adherence.cmake` with a `--findings` case; existing goldens in `tests/fixtures/r6_adherence` unchanged
- [X] T015 [P] [US4] Add one line for `--findings` to `docs/cli/README.md`

## Phase 7: US5 - Selection filter (P2)

- [X] T016 [US5] Write the `selection` cases: counts per severity reported; notes selection keeps findings whose note ids intersect; track selection keeps that track's findings and song-wide ones; range selection keeps those whose tick span overlaps; hard before advisory
- [X] T017 [US5] Implement `findingsForSelection` in `src/shell/inspector.cpp`

## Phase 8: Polish

- [X] T018 Re-run `cmake --preset windows-msvc-ninja`; build through the token; run `-R "^core\.(inspector_findings|shell_inspector|findings)$|^cli\.(adherence|r6_studio_adherence)|^(governance|docs)\."`; fix failures
- [X] T019 Tick tasks, commit `MG-1055 implement: ...`, push

## Dependencies

MG-1054 T004/T005 → all. US1 → US2..US5 (shared file). US4 independent of US3/US5 except the shared `inspectorFindings`.

## Parallel examples

T015 (docs) alongside any story; test-case writing for US3 and US5 in the same file is serial.

## Strategy

MVP = US1 (hanging note) + US4 flag; then US2, US3, US5.

## Phase 9: Convergence

- [X] T020 Reconcile the no-unique-match hanging-note case per FR-001 (contradicts): the code reports it song-wide at the warning tick with `smf_track`, because `ImportReport` carries only the SMF track index and the import splits one SMF track into one composition track per channel (no SMF-to-composition map); amend FR-001 to that rule as a lead decision (reversible: a later import map can locate the track)
