# Tasks: Headless production MIDI equals the studio window's, for one revision (MG-1786)

**Input**: specs/1786-mg-1786-exported-midi-or-package-operator-create/ (plan.md, spec.md, research.md, data-model.md, contracts/default-options.md)

**Feature CTest regex**: `^backlog\.cap_0299\.ac02_cli_production_midi_equals_studio$`; with the parity checks
`^(governance\.r6_cli_parity(_planted)?|cli\.r6_parity_golden)$`; touched areas: `^backlog\.cap_0172\.`, `^cli\.studio_export_production`,
the studio CLI suite (`^cli\.studio\.`), and `^governance\.(interface_index|r6_test_honesty)$`.

**Planted faults**:
- `production-drop-conductor` (inside the test only): a copy of the headless `song/` tree has track 1 removed from `song.mid`;
  the comparison must fail and name `song.mid`.
- The existing `governance.r6_cli_parity_planted` cases still fail as planted (no new case: the check already refuses an IA seam
  that names a non-seam command, parity_check.cpp:219).

## Phase 1: Setup

- [X] T001 Add a planted two-revision workspace builder to tests/cli/export_cli_production_revision.cmake (first line `cmake_minimum_required(VERSION 3.25)`): `midigenesis_ws create`, import a planted 3-track song with a tempo change, one manual edit commit; record revision R1 (the older one)

## Phase 2: Foundational

- [X] T002 Add `defaultProductionOptions(const std::string& name, int ppq)` to include/midigenesis/export/production_midi.h (after `ProductionOptions`, line 76) and src/export/production_midi.cpp: "name = name; articulation = builtin \"none\" map for ppq; excludeMuted = false; programChanges = true; songMarks = false; lanes, clips, laneReport empty; createFolders = false; test hooks empty"

## Phase 3: User Story 1 - One revision, the same production folder from both routes (P1)

**Independent test**: both routes' `song/` trees match by path and sha256; the conductor drop is caught.

- [X] T003 [US1] Start the `format == "production"` branch of src/cli/studio/studio_album_export.cpp (~line 401) from `defaultProductionOptions(kSongStem, score.timeMap.ppq())`, then apply exclude-muted, no-program-changes, articulations and clips as today
- [X] T004 [US1] Add mode `window_production WORKSPACE REVISION PARENT` to tests/core_standalone/export_guard_check.cpp: read-only open, `snapshotAt(REVISION)`, `exportProductionMidi(score, PARENT, defaultProductionOptions("song", ppq))`
- [X] T005 [US1] Finish tests/cli/export_cli_production_revision.cmake: headless `midigenesis_ws studio export <ws> --format production --revision R1 --out A`, the test mode into B, compare sorted relative paths and sha256 of A/song and B/song, check with `mg_oracle_smf` that track 1 of song.mid holds the tempo and meter metas, then the planted conductor drop on a copy of A must fail naming song.mid; print `export_cli_production_revision: OK`
- [X] T006 [US1] Register `backlog.cap_0299.ac02_cli_production_midi_equals_studio` in tests/cli/CMakeLists.txt beside `backlog.cap_0172.ac01_studio_export_production_midi` (PASS_REGULAR_EXPRESSION `export_cli_production_revision: OK`, TIMEOUT 300)
- [x] T007 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: governance.r6_cli_parity no. 4598 Passed; it checks that src/gui/mainwindow.cpp makes this call, now at :3680) [US1] Split MG-1786b (studio window slot): `MainWindow::exportProductionMidiTo` in src/gui/mainwindow.cpp (~2235) builds its options with `defaultProductionOptions(name, doc_->comp().timeMap.ppq())` plus `failAfterFile`

## Phase 4: User Story 2 - The parity map tells the truth (P2)

- [X] T008 [US2] In tests/cli/studio/parity/parity-map.json, entries `action:actionExportProductionMidi` and `dialog:QFileDialog:Export production MIDI into`: replace the reason "the CLI export has no production-MIDI format" with the plan's reason (format-level pair; `export`'s seam is exporter::exportBundle; known gap, never counted as parity, MG-1786)
- [X] T009 [US2] Search tests/resources/generated/reference/cli/parity-report.md and tests/cli/studio/parity/parity-map.json for "no production-MIDI format" after T008 and require 0 hits (SC-003); record the count in the commit
- [X] T010 [US2] Regenerate tests/resources/generated/reference/cli/parity-report.md with `mg_core_tests r6_cli_parity_check map <root> --write`
- [x] T011 (the same log and test, no. 4598; it also refuses a report that is out of date) [US2] Split MG-1786b (studio window slot): add `exporter::defaultProductionOptions(` to the two entries' `gui[].calls` (file src/gui/mainwindow.cpp) in tests/cli/studio/parity/parity-map.json, keep `kind: divergent`, regenerate the report

## Phase 5: Polish

- [x] T012 (the same log, cli.studio_export_production no. 4191 and backlog.cap_0172.ac01_studio_export_production_midi no. 4192 Passed) Byte check: `cli.studio_export_production` and `backlog.cap_0172.ac01_studio_export_production_midi` pass unchanged (the defaults equal today's options); name any golden that changes (none expected)
- [x] T013 (gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c: cli.studio_export_production no. 4213, backlog.cap_0172.ac01_studio_export_production_midi no. 4214, backlog.cap_0299.ac02_cli_production_midi_equals_studio no. 4215 Passed; no row in core-step-dropped-tests.tsv is needed, the test is registered only where midigenesis_ws is built; honesty entry tests/r6/end_user_paths/honesty-reasons.json; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-low-2-fixed-1231.md, section MG-1786, sha256 77b62974d6, and reads-low-3-fixed-1231.md, part 2, sha256 70e3f89516) Run the feature regex and touched-area tests through the test token; add rows for new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them; add an honesty-reasons entry if the new script needs one
  Facts for the reader (2026-12-31). Gate 37 (68740bde79, run 20261231T091106Z): `backlog.cap_0299.ac02_cli_production_midi_equals_studio` no. 4211 Passed.
  No row in core-step-dropped-tests.tsv is needed: the test is registered only `if(TARGET midigenesis_ws)` (tests/cli/CMakeLists.txt:1844), and that
  program is built only with Qt (src/CMakeLists.txt:211-214), so the Qt-free build has no such test to drop. The honesty entry is there
  (tests/r6/end_user_paths/honesty-reasons.json:1798-1800).

## Dependencies

T001 before T005. T002 before T003, T004, T007. T004 before T005; T005 before T006. T008 before T010. T007 before T011.
Split MG-1786b = T007 and T011.

## Parallel examples

T003 and T004 (different files); T008 and T009.

## Implementation strategy

MVP split a: T001-T006, T008-T010, T012-T013. Then MG-1786b in the studio window slot.
