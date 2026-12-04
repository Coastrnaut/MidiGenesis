# Tasks: Frozen brief and fixture sets (MG-659, R6-004)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/fixture-manifest.md, quickstart.md
**Tests**: required (preamble S5, test-first). Named test: `governance.r6_fixture_manifest`. Every planted defect of
the self-test is written before the fixture or rule it guards and fails until that part exists.
**Kind**: research-only (no native build; configure only after registering the CTest).

## Phase 1: Setup

- [X] T001 Add `tests/fixtures/r6/main/** -text` and `tests/fixtures/r6/manifest.json -text` (LF bytes, stable hashes) to .gitattributes
- [X] T002 Create the folders tests/fixtures/r6/main/{briefs,sidecars,songs}/ and tests/r6/fixture_manifest/

## Phase 2: Foundational (blocks every story)

- [X] T003 Write the seeded target draw in tests/r6/fixture_manifest/draw_targets.py: `random.Random(20261203)`, genres pop, rock, jazz, folk, ambient, house, hiphop, chamber, levels 1..3, brief number 3 x genre index + level, draw order tempo, metre, key, form; repeated section names get " 1", " 2"; `stated_in_text` per level (L1 tempo, metre, key; L2 + length; L3 + sections); `--write` writes the 24 sidecars, default prints the draw as JSON
- [X] T004 Write the check skeleton tests/r6/fixture_manifest/check_fixture_manifest.py (`--self-test`, `--all`, `--write-manifest`, repository mode printing `fixture manifest: OK (...)`), importing `validate` from tests/r6/holdout_sealed/check_holdout_sealed.py
- [X] T005 Register `governance.r6_fixture_manifest` (`python -I ... --all`, PASS_REGULAR_EXPRESSION "fixture manifest: OK", TIMEOUT 300, LABELS governance) in tests/governance/CMakeLists.txt beside governance.r6_holdout_sealed

## Phase 3: User Story 1 - Experiments read one frozen, hashed input set (P1)

**Independent test**: `--all` recomputes every hash and the set hash.

- [X] T006 [US1] Self-test cases first in check_fixture_manifest.py: changed byte (named file), unlisted file, missing file, wrong set hash, missing authorship field; each must fail and the clean copy must pass
- [X] T007 [US1] Implement the manifest writer and verifier (contract fields in order, files sorted by path, set hash = sha256 of `<sha256>  <path>` lines joined with LF, CR refused) in check_fixture_manifest.py
- [X] T008 [US1] Write tests/fixtures/r6/manifest.json with `--write-manifest` after all fixtures exist (authorship: Claude Code agent session, model id claude-opus-5-5, 2026-12-04, llm_written_plans; run seeds 20261203..20261212; bootstrap seed 20261203)

## Phase 4: User Story 2 - Every brief carries checkable targets (P1)

**Independent test**: every sidecar validates and matches the redraw; every stated target is found in the prose.

- [X] T009 [US2] Self-test cases first: invalid sidecar (missing `key`), bars not summing to `length_bars`, stated tempo missing from prose, unstated length present as `<n> bars`, redraw mismatch, shared 6+ word sentence across two briefs, wrong genre/level counts
- [X] T010 [US2] Implement sidecar validation (R6-245 schema, `brief_id` = file stem `main-NN`, bars sum), redraw comparison, prose rules (tempo token; metre literal or alias; key tonic plus mode; length `<n> bars`/`<n>-bar`/`<n> measures`; sections in order with bar count within 60 characters) and the paraphrase guard in check_fixture_manifest.py
- [X] T011 [US2] Generate the 24 sidecars with `python -I tests/r6/fixture_manifest/draw_targets.py --write` into tests/fixtures/r6/main/sidecars/
- [X] T012 [US2] Write the 24 paraphrased briefs tests/fixtures/r6/main/briefs/main-01.md .. main-24.md (line 1 provenance comment, then prose stating exactly the level's targets)

## Phase 5: User Story 3 - The sealed holdout stays sealed (P1)

**Independent test**: manifest seal hash equals the seal file; no fixture hash in the seal; holdout folder holds only the seal.

- [X] T013 [US3] Self-test cases first: stale seal reference in the manifest, planted seal line equal to a fixture hash (leak), extra file under holdout/
- [X] T014 [US3] Implement the seal parse (counts from path patterns: 30 briefs, 30 sidecars, 12 songs), seal sha256/set hash comparison, leak and extra-path checks in check_fixture_manifest.py; never open {main}/out/r6-holdout

## Phase 6: User Story 4 - A fixture change after a registered run is detectable (P2)

**Independent test**: planted result records under a temporary results folder.

- [X] T015 [US4] Self-test cases first: recorded `fixture_set_sha256` differs without deviation entry (fails, names the result), same with a deviations.md naming the current hash (passes), no results (passes, 0 compared)
- [X] T016 [US4] Implement the scan of docs/lab/engineering/rounds/round6/results/**/*.json for `fixture_set_sha256` / `fixture_manifest_sha256` and the deviations.md rule (same folder or parent) in check_fixture_manifest.py

## Phase 7: User Story 5 - Fixtures are written for the project (P2)

**Independent test**: provenance lines present; imitation phrases refused.

- [X] T017 [US5] Self-test cases first: brief with "in the style of", song without provenance line, song whose KEY/TEMPO/METER/SECTION plan differs from its sidecar, seed-list rule mismatch
- [X] T018 [US5] Implement the provenance and imitation-phrase checks, the song parser (KEY, first TEMPO, first METER, SECTION lines) and sidecar comparison, and the seed-list recomputation (seed = 20261203 + 1000 x (transform index + 1) + song number) in check_fixture_manifest.py
- [X] T019 [US5] Write the 24 MGL songs tests/fixtures/r6/main/songs/main-01.mgl .. main-24.mgl (provenance `//` lines, realise brief NN) and validate each with the offline product validator (MCP `mgl.validate`); record results in .autonomy/evidence/MG-659/mgl-validate.json
- [X] T020 [US5] Write tests/fixtures/r6/main/planted-transform-seeds.json (7 transforms x 24 songs = 168 entries)
- [X] T021 [US5] Write tests/fixtures/r6/README.md: provenance per file, draw procedure and genre tables, level rule, seed rules, holdout reference, how experiments cite the set (LLM-written plans, `fixture_set_sha256`)

## Phase 8: Polish and verification

- [X] T022 Run `python -I tests/r6/fixture_manifest/check_fixture_manifest.py --all`; fix until `fixture manifest: OK`
- [X] T023 `git merge main` (commit at once), then `cmake --preset windows-msvc` (configure only)
- [X] T024 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_fixture_manifest)"` reports Total Tests: 1
- [X] T025 Run `R6RX='^^(governance\.r6_fixture_manifest)'` ctest in windows-msvc-release and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; core-release skipped (research-only, B6)
- [X] T026 Write evidence .autonomy/evidence/MG-659/ (commands, exit codes, log sha256, revision) and check `grep -c "\- \[ \]" specs/659-mg-659-frozen-brief-and-fixture-sets/checklists/*.md` prints 0 per file
- [X] T027 Final report (P9) to the lead

## Dependencies

Setup -> Foundational -> US1..US5 (US2 fixtures before US5 songs; T008 manifest after T011, T012, T019, T020) ->
Polish. Within each story the self-test task precedes its implementation.

## Parallel opportunities

T011/T012 (sidecars, briefs) and T019/T020 touch disjoint files; the check tasks share one file and run in order.

## Implementation strategy

MVP = US1 + US2 (hashed briefs with targets); then US3 guard, US4 guard, US5 songs and provenance.
