# Tasks: MG-3680 amendment 001 · V2 re-export and census dispositions

**Input**: the design documents in `specs/3680-mg-3680-gated-reproof/amendments/001/`: spec.md, plan.md, research.md,
data-model.md and contracts/reprove-amendment-001.md.

**Tests**: required. The planted cases come from SC-A01..SC-A06. Every test uses synthetic charts and MIDI only.

## Phase 1: Setup

- [x] T001 Declare the amendment in include/midigenesis/orchestration/factory_reprove.h. Add `kReproveCensusLabels` (the eight labels "invalid, pending, revoked, copy, broad, mismatch, historical, cited") and `kReproveCensusFile` = "census.tsv". Extend the header comment to cover the kinds `reexport` and `record`, the codes `reprove.reexport_differs` and `reprove.not_reprovable`, the outputs reexport/<id>.mid and census.tsv, and the spec path amendments/001.

## Phase 2: Foundational

- [x] T002 Extend `readPlan` in src/orchestration/factory_reprove.cpp:
  - Every kind accepts an optional `census`. It must be "a list of labels from the fixed set", and an unknown label, a repeated label or a non-string refuses the plan with factory.usage.
  - Every kind accepts an optional `historical {maker, scorer}`, where each value is "a string or null".
  - Kind `reexport` needs `dialect`, `chart`, `midi` and a non-empty `credit`. Its id must match "`[A-Za-z0-9._-]{1,128}`, not `.` or `..`".
  - Kind `record` needs a non-empty `reason`.
  - `chart` and `midi` of a reexport pass the holdout guard.
  - The kind error message names all four kinds.
- [x] T003 Add the raw Standard MIDI file event lister to src/orchestration/factory_reprove.cpp (research R1):
  - It lists, per track, every event as {track, absolute tick, full status and data bytes}, writing running status in full and leaving out end-of-track.
  - It reads only inside each track's declared length. A malformed file yields "unparsed".
  - It provides a merge by tick, then track, then position.
  - It provides the comparison of two event lists, which gives the differing count and the first difference (`track, tick, archived, reexported` as lowercase hex or null). A position differs when track, tick or bytes differ. Each extra position counts as one difference.

## Phase 3: User Story 1 - Re-export a credited V2 sheet (P1)

**Goal**: rebuild a V2 sheet with its V1 credit on the running build and report a difference table.
**Independent Test**: core.factory_reprove re-export cases (equal, credit only, control, note, nothing built).

- [x] T004 [US1] Implement `reproveReexport` in src/orchestration/factory_reprove.cpp:
  - **Missing input**: a missing or unreadable chart or MIDI quarantines the item with `reprove.input_mismatch`.
  - **Build**: compile with `chart::compileChart` and `ExpandOptions::credit` = the item credit.
  - **Hashes**: record the hashes and `bytes_equal`.
  - **Conductor**: "equal" / "credit only" (track 0 equal once FF 01 text events are left out) / "differs" / "unparsed".
  - **Comparisons**: record the track counts, `events {differing, first}`, and `controls {differing, first}` over status 0xA0-0xEF, excluding notes 0x80/0x90.
  - **Quarantine**: any byte difference, or nothing built (with `why`), quarantines the item with `reprove.reexport_differs`.
  - **Result fields**: the result carries `builds {made, reproved}`, `credit` and `purpose` (default "unstated").
  - **Bytes**: keep the re-exported bytes for writing.
- [x] T005 [US1] Write each re-export to `reexport/<id>.mid` inside the new report folder before reprove.json is placed, in src/orchestration/factory_reprove.cpp. A write failure returns factory.io and reprove.json is not placed. The result names `file`, or null when nothing was built.
- [x] T006 [US1] Add the core checks in tests/core_standalone/factory_reprove_check.cpp. Compile tests/fixtures chart funk-002 in the test with credit "V1 credit", and plant these cases:
  - archived = same bytes, giving reproved, 0/0 differences and the file equal to the archive;
  - archived built with credit "Other", giving credit only and 0 events or controls differing;
  - one CC event inserted before end-of-track in the last track, giving controls differing 1 and events differing at least 1;
  - one note-on pitch byte changed, giving events differing at least 1, controls 0 and conductor equal;
  - a chart that builds nothing, giving reexport_differs with `why` and no file;
  - a missing MIDI, giving input_mismatch;
  - the archived files unchanged afterwards.

## Phase 4: User Story 2 - Every census row gets one disposition (P1)

**Goal**: census labels, record items, per-label counts and census.tsv.
**Independent Test**: a plan with every label, a record item and an unlabelled item; census.tsv has one row per result and the counts add up.

- [x] T007 [US2] Implement `reproveRecord` in src/orchestration/factory_reprove.cpp. It is quarantined with `reprove.not_reprovable` and the reason, and reads no file.
- [x] T008 [US2] In src/orchestration/factory_reprove.cpp, copy `census` (or an empty list) and `historical` (or nulls) into every result: songs once per attempt, steps, re-exports and records. Add these to the report:
  - `census` {label: {items, reproved, quarantined}}, "counted in results";
  - the totals `reexports`, `reexports_differ` and `records`;
  - `census_file`.
- [x] T009 [US2] Write census.tsv in src/orchestration/factory_reprove.cpp:
  - the header "item kind labels state codes made scored reproved historical_maker historical_scorer purpose", tab-separated;
  - one row per result in report order;
  - labels and codes joined with commas;
  - `-` for empty values, with tabs, CR and LF replaced by spaces;
  - placed through a temporary name before reprove.json.
- [x] T010 [US2] Add the core checks in tests/core_standalone/factory_reprove_check.cpp:
  - refusals with nothing written: unknown label, repeated label, census not a list, record without reason, reexport without credit, unsafe reexport id ("../x");
  - a plan with all eight labels across re-export, record and unlabelled items;
  - census.tsv has the header plus one row per result, and its columns match;
  - per-label reproved + quarantined = items;
  - a second run of the same plan into another folder gives byte-identical reprove.json, census.tsv and re-export files (FR-A12a).

## Phase 5: User Story 3 - Historical maker and scorer apart from the replay (P2)

**Goal**: historical text verbatim, builds unchanged.
**Independent Test**: an item with historical text keeps it in the result and in census.tsv.

- [x] T011 [US3] Add a core check in tests/core_standalone/factory_reprove_check.cpp: a record and a re-export with `historical {maker: "inferred mwbin", scorer: null}` carry it verbatim in the result and in census.tsv (`-` for null), and their `builds` hold only made and reproved.

## Phase 6: Polish and Cross-Cutting Concerns

- [x] T012 [P] Extend tests/cli/factory_reprove.cmake with an end-to-end run. Re-export items for the funk-002 dev chart with the credit its MIDI was built with (reproved) and with another credit (quarantined, conductor "credit only"), plus a record item with census labels. Check exit 5, census.tsv rows, the reexport/ files, and that the archived chart and MIDI are unchanged. Keep every existing expectation.
- [x] T013 [P] Document the new kinds, labels, codes and outputs in docs/cli/README.md, section "Factory re-proof (MG-3680)", naming amendment 001.
- [x] T014 Build Release (agent-ninja-release, build token, -j 8 below normal) and run `ctest -R "^(core|cli)\.factory_reprove$"` plus `^(cli\.factory_|core\.factory_)`. Record the pass lines in quickstart.md.

## Phase 7: User Story 4 - Harness items (lead addition, P1)

**Goal**: re-prove harness song folders (source, MIDI and prompt, with no song record) through one path that also
serves the V2 re-exports and the census rows (FR-A14..A19).

**Independent test**: planted harness folders in the check's temporary folder only. No real songs.

- [x] T015 [US4] Extend the amendment comment in include/midigenesis/orchestration/factory_reprove.h with the `harness` kind, `harness_lists`, and the codes harness_missing, harness_hash and midi_differs.
- [x] T016 [US4] Add plan expansion for `harness_lists` in src/orchestration/factory_reprove.cpp. Read each `{file, dialect}` relative to the plan, as tab-separated text with a header row. Required columns: id, folder, midi, midi_sha256, prompt_sha256, arm. Optional columns: kind, source, prompt, chart, credit, state, reasons, census, purpose, maker, scorer; reasons and census are comma-joined. Turn each row into an item before validation. Refuse the plan with `factory.usage` for an unreadable list, a missing column or a duplicate id.
- [x] T017 [US4] Add validation of the `harness` kind in readPlan in src/orchestration/factory_reprove.cpp. A safe id is required. dialect, folder, midi and arm must be strings and not empty. archived_rules and current_rules must be judge-400 or judge-strict. Optional `archived` holds state ready or held, and reasons as a list of strings. A reexport item may name `folder` and `midi_sha256`.
- [x] T018 [US4] Implement reproveHarness in src/orchestration/factory_reprove.cpp:
  - Check that the files exist and that the hashes match (harness_missing, harness_hash).
  - Call computeAttempt twice (attempt 1, kind first, joinedReply false, the item's credit and number), once with the archived rule set and once with the current one.
  - Write archived_judge and current_judge, each with rules, state, sorted reasons and midi_sha256.
  - Set rule_change.
  - Quarantine with midi_differs when the archived-rules MIDI hash (null if none was built) differs from the archived MIDI.
  - Quarantine with decision_differs when the given archived state or reasons differ.
- [x] T019 [US4] In src/orchestration/factory_reprove.cpp:
  - Dispatch the `harness` kind in reprove() and add the `harness` total.
  - Resolve a reexport item's `folder`, and check its midi_sha256 with the same codes.
  - Give harness items census and census.tsv rows like any other item.
- [x] T020 [US4] Add planted harness cases to tests/core_standalone/factory_reprove_check.cpp:
  - The cases: exact, missing MIDI, missing prompt hash, different prompt hash, different credit (midi_differs), different archived state (decision_differs).
  - A harness_lists file with harness and reexport rows.
  - Refusals for a list missing a column and for a duplicate id.
  - A byte check of the planted folders before and after the run.
- [x] T021 [US4] Add a CLI case to tests/cli/factory_reprove.cmake: a harness_lists run over planted folders, checking the exit code, the harness total, the census.tsv rows and the folders unchanged.
- [x] T022 [P] [US4] Document the harness items and harness lists in docs/cli/README.md, in the amendment 001 subsection.
- [x] T023 [US4] Rebuild and run the targeted tests (slot6-testH set). Record the pass lines in quickstart.md.

## Dependencies

- T001 comes first.
- T002 and T003 block US1. T002 blocks US2 and US3.
- US1 (T004-T006) and US2 (T007-T010) touch the same file and run in order. US3 (T011) follows T008.
- T012 and T013 can run in parallel after T009. T014 comes last.
- US4: T015 through T019 in order. T020 and T021 come after T019. T022 can run in parallel. T023 comes last.

## Parallel opportunities

- T012 (CMake test script) and T013 (docs) touch different files.

## Implementation strategy

MVP is US1, the re-export table, which is the handoff's action 26. Then add US2, census dispositions (action 27), and
US3. Build once at the end, with targeted tests only.
