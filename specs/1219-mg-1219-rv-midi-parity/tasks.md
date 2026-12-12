# Tasks: real_validation CLI MIDI parity (MG-1219)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/parity.md

## Phase 1: Foundational

- [x] T001 `SongKeeper::begin` appends ` --backend cli` to the command text when the run's backend is cli (API text unchanged) in tests/tools/real_validation.cpp

## Phase 2: User Story 2 - CLI songs in their own arm (P1)

- [x] T002 [US2] aisong keeps CLI songs under the arm `<provider>-cli` ("a provider name that already ends with `-cli` is not changed again") in tests/tools/real_validation.cpp

## Phase 3: User Story 1 - Same answers, same song (P1)

- [x] T003 [US1] aisong result `final` block gains `song_sha256` and `plan_sha256` ("present only when `song_kept` is true") on both backends in tests/tools/real_validation.cpp
- [x] T004 [US1] Test `midiParityAcrossBackends`: aisong on the API mock and on the CLI fakes with the same script; equal `.mid`/`.mgl`/`.mgproj` sha256 and `final.song_sha256`/`final.plan_sha256`; CLI index rows arm `claude-cli`, command ends ` --backend cli`; API rows arm `claude`, no `--backend`; fullsong tool_use on both backends with equal `report.final.hash`, stage draft hashes, merged/failed/quarantined lists, note and track counts, in tests/qt/test_real_validation_cli.cpp

## Phase 4: User Story 3 - Keep-copy (P2)

- [x] T005 [US3] In the same test, the CLI aisong run with `--keep-copy` writes `keep-copy.json` with `verify.verified: true` and one row with arm `claude-cli`, in tests/qt/test_real_validation_cli.cpp

## Phase 5: Polish

- [x] T006 Record divergence D-1219-1 (no index column) in the header comment of tests/tools/real_validation.cpp; run test_real_validation_cli and the governance/docs tests

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 (one file each side; no parallel tasks). MVP: T001-T004.
