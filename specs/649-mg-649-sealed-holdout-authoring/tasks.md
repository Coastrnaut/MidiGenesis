# Tasks: Sealed holdout authoring

**Input**: Design documents from `specs/649-mg-649-sealed-holdout-authoring/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: required (preamble S5). Named test: `governance.r6_holdout_sealed` (`tests/r6/holdout_sealed/check_holdout_sealed.py`, repository mode plus `--self-test` negative cases). Each negative case is written before the code path or data it guards and fails first.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Record every file read so far for the authoring record (CLAUDE.md, docs/lab/round6/prompts.md preamble and R6-245 section, scripts/speckit_feature.py output, docs/lab/engineering/rounds/round6/id-map.json, docs/lab/engineering/rounds/round6/round6-plan.md excerpts, bootstrap-dry-run.md excerpts, .gitignore, .gitattributes, tests/CMakeLists.txt excerpts, scripts/repo_files.py, spec templates, constitution headings) in a scratch list kept outside the repository, appended to as work proceeds
- [X] T002 Add `tests/fixtures/r6/holdout/** -text` and `tests/fixtures/r6/brief-targets.schema.json text eol=lf` to .gitattributes

## Phase 2: Foundational (blocking)

- [X] T003 Create the checker skeleton tests/r6/holdout_sealed/check_holdout_sealed.py (stdlib, `python -I`, `--repo`, `--holdout-root`, `--self-test`; resolves `{main}` as the parent of `git rev-parse --path-format=absolute --git-common-dir`; prints `holdout sealed: OK` / `self-test: OK`, exit 1 with named defects otherwise)
- [X] T004 Register `governance.r6_holdout_sealed` in tests/CMakeLists.txt next to governance.round6_bootstrap (runs the checker with `--self-test` then repository mode via a `--all` flag; PASS_REGULAR_EXPRESSION `holdout sealed: OK`; TIMEOUT 300) and re-run `cmake --preset windows-msvc` (configure only)

## Phase 3: User Story 1 - sealed, verifiable hash file (P1) MVP

**Independent test**: `python -I tests/r6/holdout_sealed/check_holdout_sealed.py --self-test` and repository mode.

- [X] T005 [US1] Self-test cases (fail first): valid 72-line file passes; changed file line, missing line, wrong count (71/73), unsorted paths, duplicate path, duplicate hash, wrong set hash, backslash or absolute path, uppercase hex, extra blank line, missing hash file → each fails naming the defect; in tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T006 [US1] Implement hash-file parsing per contracts/sealed-sha256-format.md ("Exactly 30 paths `briefs/brief-NN.md`, 30 `sidecars/brief-NN.targets.json`, 12 `songs/song-NN.mgl`"; set = sha256 of "\n".join(file_lines)) and the optional file-against-hash comparison plus sidecar schema validation when the holdout root exists (skip printed otherwise; a planted mismatch or invalid sidecar fails) in tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T007 [US1] Write the seal helper tests/r6/holdout_sealed/seal_holdout.py: checks counts and names, validates every sidecar against the schema (stdlib subset validator; length_bars value equals the sum of section bars; brief_id equals the file stem), writes tests/fixtures/r6/holdout/sealed.sha256, prints the verification summary as JSON

## Phase 4: User Story 3 - brief-target schema (P2; written before any holdout file)

- [X] T008 [US3] Self-test cases (fail first): schema missing a required target, a target without `stated_in_text`, invalid JSON → fail; in tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T009 [US3] Write tests/fixtures/r6/brief-targets.schema.json per data-model.md (schema const `midigenesis.r6.brief_targets.v1`; tempo_bpm "value integer 30..300"; metre pattern `^[1-9][0-9]?/(1|2|4|8|16)$`; key pattern `^[A-G](#|b)? (major|minor|dorian|phrygian|lydian|mixolydian|locrian)$`; length_bars "integer 1..512"; sections "non-empty ordered array of `{name: string, bars: integer >= 1}`"; each target `{value, stated_in_text}` with no other keys) and implement the schema check; commit the schema before writing holdout files

## Phase 5: Authoring (US1 data)

- [X] T010 [US1] Read docs/mgl/README.md, docs/mgl/mgl-1.schema.json and docs/samples/*.mgl (add each to the read list)
- [X] T011 [US1] Write 30 briefs to {main}/out/r6-holdout/briefs/brief-01.md..brief-30.md (original prose, 20..200 words, no artist or song names, mixed stated and unstated targets)
- [X] T012 [US1] Write 30 sidecars to {main}/out/r6-holdout/sidecars/brief-NN.targets.json valid against the schema
- [X] T013 [US1] Write 12 original MGL songs to {main}/out/r6-holdout/songs/song-01.mgl..song-12.mgl from the MGL documentation only
- [X] T014 [US1] Run seal_holdout.py to write tests/fixtures/r6/holdout/sealed.sha256 (30/30/12, 30 sidecars valid); commit only the hash file

## Phase 6: User Story 2 - no holdout file in the repository (P1)

- [X] T015 [US2] Self-test cases (fail first): planted repository file equal to a listed holdout file (renamed) fails naming it; planted extra file under tests/fixtures/r6/holdout/ fails; in tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T016 [US2] Implement the repository scan via scripts/repo_files.py (tracked plus untracked non-ignored, files up to 1 MiB hashed) in tests/r6/holdout_sealed/check_holdout_sealed.py

## Phase 7: User Story 4 - owned and auditable authoring (P2)

- [X] T017 [US4] Self-test cases (fail first): record listing an instrument path (each FR-007 pattern), record without model_id, date or files_read, set_sha256 differing from the hash file, id map with R6-245 batch 5 → fail; in tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T018 [US4] Implement the authoring-record check per contracts/authoring-record.md and the batch rule (R6-245 `batch` < 5 in docs/lab/engineering/rounds/round6/id-map.json) in tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T019 [US4] Write .autonomy/evidence/MG-649/holdout-authoring.json (model_id, date, files_read, counts, set_sha256, verification, provenance, network)

## Phase 8: Polish and evidence

- [X] T020 Merge main (finish and commit the merge before testing)
- [X] T021 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_holdout_sealed)"` gives Total Tests: 1
- [ ] T022 Run `R6RX='^^(governance\.r6_holdout_sealed)'` ctest and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; report failures that need built binaries as such (research-only: no native build, no core-release build)
- [ ] T023 Write .autonomy/evidence/MG-649/test-run.json (commands, exit codes, log sha256, revision) with the logs beside it
- [ ] T024 Checklist count: `grep -c "\- \[ \]" specs/649-mg-649-sealed-holdout-authoring/checklists/*.md` prints 0 for each file
- [ ] T025 Final report (P9)

## Dependencies

Setup → Foundational → US1 parser (T005-T007) → US3 schema (T008-T009, committed before T011) → authoring (T010-T014) → US2 (T015-T016) → US4 (T017-T019) → Polish. US2 and US4 checks are independent of each other ([P] not used: all checks share one checker file).

## Implementation strategy

MVP = US1 (hash file sealed and verifiable). Then US3 schema, the authoring itself, US2 and US4 checks, evidence.
