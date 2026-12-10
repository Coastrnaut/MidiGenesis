---
description: "Tasks for MG-1088 DAW report schema 2 and exact comparator"
---

# Tasks: DAW report schema 2 and exact comparator

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/report-schema-2.md, quickstart.md
**Tests**: requested by the spec (FR-009, FR-010); fixtures and expected lines come before the comparator change.

## Phase 1: Setup

- [X] T001 Write the fixture MIDI file `tests/daw/fixtures/odd_meter_schema2/inputs/odd_meter.mid` from the data-model.md fixture table (format 1, division 480, conductor + Keys + Bass) and its `inputs/manifest.json` (`files` {odd_meter.mid: sha256}, `smf_export_version` 3); the bytes are produced once by a throwaway script outside the repository (not repository tooling) and confirmed with `mg_oracle_smf --tuples` / `--dump` against the table
- [X] T002 Copy the same MIDI and manifest to `tests/daw/fixtures/odd_meter_schema1/inputs/`

## Phase 2: Foundational

- [X] T003 Write the schema 1 report `tests/daw/fixtures/odd_meter_schema1/reports/odd_meter.json` (schema 1 fields only, values agreeing with the file: tracks Keys/Bass with one MIDI item each, summaries, tempo_timesig_markers 120 BPM 7/8 at 0, 100 BPM at 3.5 QN, 4/4 at 7.0 QN, project marker "Verse" at 3.5 QN)
- [X] T004 Produce `tests/daw/fixtures/odd_meter_schema1/comparison.json` with the pre-feature comparator (build at dcccaded1, `mg_repo_check daw-reaper-reports <copy> --write`) before any change to `tools/repo_check/checks/daw_reports.cpp`, and commit it unchanged
- [X] T005 Write the schema 2 report `tests/daw/fixtures/odd_meter_schema2/reports/odd_meter.json`: the schema 1 report plus `"schema_version": 2` and per MIDI item `note_list` (every note: channel, pitch, velocity, start_ppq, end_ppq, start_qn, end_qn, muted; sorted by start_ppq, channel, pitch, end_ppq, velocity; "duplicates kept") and `event_list` (kind cc|program|pitch_bend|channel_pressure|poly_aftertouch, channel, number only for cc/poly, value "bend -8192..8191", ppq, qn), one object per line so each planted replacement matches once

## Phase 3: User Story 1 - every note checked (P1) MVP

**Independent test**: agreeing run passes `notes_exact`; interior pitch, end, velocity and duplicate plants fail with it.

- [ ] T006 [US1] Write `tests/daw/planted.txt` rows `name|check|old text|new text|expected fragment` for interior_pitch, note_end, velocity, duplicate (data-model.md "Planted negatives")
- [ ] T007 [US1] Write the driver `tests/daw/ReaperSchema2Exact.cmake`: copy the schema 2 fixture to the work dir, run `mg_repo_check daw-reaper-reports RUN_DIR`, require exit 0 and `notes_exact agree`/`controls_exact agree`; then per planted row require the old text exactly once, write the changed report into a fresh copy, require exit 1, `<check> DIFFER`, the fragment, and `note_counts agree` and `pitch_range agree`; then two malformed cases (`schema_version` 2 changed to 3 gives exit 1 and `unsupported report schema 3`; the first `"note_list"` key renamed gives `schema 2 report has no note list`); print `reaper schema2 exact: OK (agree + 7 planted + 2 malformed)`
- [ ] T008 [US1] Register `daw.reaper_schema2_exact` and `daw.reaper_schema1_unchanged` in `tests/daw/CMakeLists.txt` (TIMEOUT 120, labels daw) and include it from `tests/CMakeLists.txt` (S1)
- [ ] T009 [US1] In `tools/repo_check/checks/daw_reports.cpp` add schema detection in `reaperRun` ("schema_version" absent/1 → unchanged path; 2 → exact checks; other → "unsupported report schema N", counted bad) and the division guard ("division D too fine for the 1e-6 QN tolerance" above 500000)
- [ ] T010 [US1] In `tools/repo_check/checks/daw_reports.cpp` add file-side note tuples (FIFO pairing per (channel, key) over the oracle events of each channel-bearing track, muted false), host-side tuples from `note_list` (QN to tick by llround, off grid when the difference exceeds 1e-6), the sorted multiset difference, and the `notes_exact` lines in the contract's forms with the 20-line cap; "schema 2 report has no note list" when absent; `report_schema: 2` per file in the record

## Phase 4: User Story 2 - every control event checked (P1)

**Independent test**: cc_value and bend_value plants fail with `controls_exact`.

- [ ] T011 [US2] In `tools/repo_check/checks/daw_reports.cpp` add event tuples (kind order cc < program < pitch_bend < channel_pressure < poly_aftertouch; number -1 when absent) and the `controls_exact` check with the same difference rules; "schema 2 report has no event list" when absent
- [ ] T012 [US2] Add the cc_value and bend_value rows to `tests/daw/planted.txt`

## Phase 5: User Story 3 - odd meter and tempo (P2)

- [ ] T013 [US3] Add the meter row (7/8 marker written as 4/4, expected check `tempo`) to `tests/daw/planted.txt`

## Phase 6: User Story 4 - schema 1 byte identity (P1)

- [ ] T014 [US4] `daw.reaper_schema1_unchanged` runs `mg_repo_check daw-reaper-reports` on a copy of `tests/daw/fixtures/odd_meter_schema1` without `--write` (exit 0, no `notes_exact` line) via the same driver in mode schema1

## Phase 7: Host script and polish

- [ ] T015 [P] In `tools/daw/reaper_import_check.lua` set `schema_version = 2` in `project_report` and add `note_list` / `event_list` to `take_report` (decoding per spec Clarifications: bend = msg3*128+msg2-8192, pressure msg2, poly key msg2 value msg3, cc msg2/msg3, program msg2; sorting as data-model.md); update the header comment (schema 2 note)
- [ ] T016 Update the header comment of `tools/repo_check/checks/daw_reports.cpp` (schema 2 checks)
- [ ] T017 Build through the build token and run targeted tests through the test token: `^daw\.`, `^governance\.daw_`, `^(governance|docs)\.`, `^repo_check\.`; record results in quickstart.md "Results"

## Dependencies

T001-T005 before T007; T004 before T009-T011 (pre-feature record); T009 → T010 → T011; T006/T012/T013 before the final T017 run; T015 independent (Lua, not executed). US1 is the MVP; US2 needs T009; US3 needs only the fixture; US4 needs T004.

## Parallel examples

T015 (Lua) can run beside T009-T011 (C++); T006/T012/T013 (planted rows) beside the comparator work.

## Implementation strategy

Fixtures first (T001-T005), then the driver with expected lines (T006-T008), then the comparator (T009-T011), then
the Lua shape (T015) and one targeted run (T017).
