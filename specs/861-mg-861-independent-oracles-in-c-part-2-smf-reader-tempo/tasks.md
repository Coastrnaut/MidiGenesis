# Tasks: Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle

**Input**: Design documents from `specs/861-mg-861-independent-oracles-in-c-part-2-smf-reader-tempo/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/oracle-cli.md
**Tests**: required (test-first). Named tests: `governance.oracle_independence`, `governance.r6_oracle_smf_parity`;
the eleven existing `oracle.*` names stay green.

## Phase 1: Setup

- [X] T001 Record the CTest name list before the change: `ctest --preset windows-msvc-release -N` to `.autonomy/evidence/MG-861/ctest-N-before.txt`
- [X] T002 Create `tests/oracles/fileformat/` and add `.gitattributes` entries so `tests/oracles/fileformat/planted/*.mid` are binary and `tests/oracles/fileformat/planted/*` and `parity-baseline.json` are `-text`

## Phase 2: Foundational (shared independent sources)

- [X] T003 [P] SHA-256 (FIPS 180-4, lower-case hex) in `tests/oracles/fileformat/sha256.h` and `sha256.cpp`
- [X] T004 [P] Strict independent SMF reader, note spans, tempo/meter lists, seconds-at, bar-to-tick in `tests/oracles/fileformat/smf.h` and `smf.cpp` (error texts equal to the Python `SmfError` texts)
- [X] T005 [P] RIFF/WAVE reader (wave-module view and raw header view) in `tests/oracles/fileformat/wav.h` and `wav.cpp`
- [X] T006 [P] Python-style value (equality and repr) and JSON conversion in `tests/oracles/fileformat/pyval.h` and `pyval.cpp`
- [X] T007 Register the four oracle targets with `mg_add_oracle_target` in `tests/oracles/CMakeLists.txt` (sources listed explicitly, `metric_family/json.cpp` shared) and re-run `cmake --preset windows-msvc`

## Phase 3: User Story 1 - C++ oracles with the same verdicts (P1)

**Goal**: every ported oracle gives the Python verdict on the same inputs. **Independent test**: the eleven `oracle.*` tests.

- [X] T008 [US1] Reader self-test (folded-in harness; 14 reader checks, 9 corrupt inputs, helpers) as `--self-test` in `tests/oracles/fileformat/smf_main.cpp` — written first, fails until T004/T009 exist
- [X] T009 [US1] Production export oracle (`check_export` port, `.mgproj` loader) in `tests/oracles/fileformat/production.h` and `production.cpp`; CLI (`EXPORT_DIR [--project] [--lanes]`, `--dump`, `--flip-byte`) in `smf_main.cpp`
- [X] T010 [P] [US1] Tempo map oracle with exact fractions and `--self-test` in `tests/oracles/fileformat/tempo_map_main.cpp`
- [X] T011 [P] [US1] Visual adapter (`fixture`, `av`) and visual feed (`feed`) oracle in `tests/oracles/fileformat/visual_main.cpp`
- [X] T012 [P] [US1] Bundle oracle in `tests/oracles/fileformat/bundle_main.cpp`
- [X] T013 [US1] Negative-control driver (six tampered copies) in `tests/oracles/fileformat/ProductionNegative.cmake`
- [X] T014 [US1] Build Release; run each C++ oracle beside its Python oracle on the current tree's reference exports and on every planted negative case (tampered production copies, corrupt files, mutated tempo fixture, refused visual documents, tampered feed and bundle copies); record both verdicts in `.autonomy/evidence/MG-861/parity.md`; fix any difference before going on

## Phase 4: User Story 3 - standing parity check (P1)

**Goal**: `governance.r6_oracle_smf_parity` holds the recorded verdicts. **Independent test**: that test.

- [X] T015 [US3] Write the planted fixtures in `tests/oracles/fileformat/planted/` (valid.mid, valid.dump.json from the Python `--dump`, 9 corrupt_*.mid, tempo_mutated.json, visual_v2.json, visual_v1_string.json, visual_schema_x.json) and the recorded Python verdicts in `tests/oracles/fileformat/parity-baseline.json`
- [X] T016 [US3] Register `governance.r6_oracle_smf_parity` in `tests/oracles/CMakeLists.txt` with pass expression `oracle smf parity: 23/23 cases` (CTest regular expressions have no back references, so the case count is fixed); run it — fails before T017
- [X] T017 [US3] Parity driver in `tests/oracles/fileformat/OracleSmfParity.cmake` (cases of plan D7, fixtures `production_midi_pkg`, `visual_feed_pkg`, `cli_bundle`); planted check: a baseline line changed by hand makes the test fail (recorded in parity.md, then restored)

## Phase 5: User Story 2 - independence covers the new oracles (P1)

**Goal**: `governance.oracle_independence` lists and passes the four new targets. **Independent test**: that test.

- [X] T018 [US2] Run `governance.oracle_independence`; confirm the generated `oracles.targets` lists `mg_oracle_smf`, `mg_oracle_tempo_map`, `mg_oracle_visual`, `mg_oracle_bundle` with no defect and the planted cases still detected; record the log

## Phase 6: User Story 4 - switch registrations, delete Python, stable names (P2)

- [X] T019 [US4] In ONE commit: switch `oracle.visual_feed_alignment`, `oracle.production_midi`, `oracle.production_midi_negative`, `oracle.smf_reader_selftest`, `oracle.tempo_map` (tests/generators/CMakeLists.txt), `oracle.export_bundle`, `oracle.production_midi_fixture` (tests/catalog/CMakeLists.txt), `oracle.cli_bundle`, `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed` (tests/mgl/CMakeLists.txt) to the C++ oracles with unchanged pass expressions; delete `tests/oracles/{tempo_map_oracle,visual_adapter,visual_feed_oracle,bundle_oracle}.py` and `tests/scripts/{test_smf_reader_independent,test_production_oracle_negative}.py`; add the header note to `tests/oracles/smf_reader_independent.py` (module of the DAW comparers until MG-862)
- [X] T020 [US4] Update `docs/guides/visual-bridge.md` and `docs/guides/daw-compatibility.md` to name the C++ oracles; run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`
- [X] T021 [US4] Re-configure, record `ctest -N` after to `.autonomy/evidence/MG-861/ctest-N-after.txt` and the diff to `ctest-N-diff.txt` (only `governance.r6_oracle_smf_parity` added)

## Phase 7: Polish & cross-cutting

- [X] T022 Portability scan of the new files (no windows.h, Win32, COM, `cmd`, `powershell`, product include) and test-count check `ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_smf_parity)"` = 2
- [X] T023 Run the named tests and the eleven `oracle.*` tests (Release); core-release build and tests skipped (B6, gate covers)
- [X] T024 Merge main (committed at once), Release build, full Release ctest `-j 8` below-normal; rerun load timeouts alone; record logs with command, exit code, sha256 and revision under `.autonomy/evidence/MG-861/`
- [X] T025 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), slot clean, P9 report

## Dependencies

Setup → Foundational → US1 (T008-T014) → US3 (needs the oracles and the parity run) → US2 (needs the targets built) → US4 (needs parity recorded) → Polish. T003-T006 parallel; T010-T012 parallel.

## Implementation strategy

MVP = US1 (the oracles and their recorded parity). Then the standing parity test, the independence confirmation, and
the single switching commit.
