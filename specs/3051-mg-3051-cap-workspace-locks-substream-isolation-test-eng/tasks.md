# Tasks: Regeneration stream isolation test (MG-3051)

**Input**: specs/3051-mg-3051-cap-workspace-locks-substream-isolation-test-eng/ (spec, plan, research, data-model, contracts/regen-isolation.md, quickstart)

**Tests**: this feature is a test (SC-001..SC-003). Feature test regex: `^backlog\.mg_3051\.` (also rerun `^core\.regen_scope` unchanged)

**Splits**: none.

## Phase 1: Setup

- [X] T001 Read include/midigenesis/generators/edit.h (RegenSpec, regenerateRegion, proposeRegeneration), src/generators/edit.cpp around `RandomStream root(spec.seed)` (~613) and `root.substream("regen:" + std::to_string(id))` (~646), tests/core_standalone/regen_scope_check.cpp (how it builds a planted Composition) and tests/regen_scope.cmake

## Phase 2: Foundational

- [X] T002 Create tests/core_standalone/regen_isolation_check.cpp with a planted 16-bar song (sections "Intro" bars 0-3, "Verse" bars 4-11, "Outro" 12-15; a chord track, a bass track with the bass role and its default engine, a drums track) and a helper `freshNotes(c, track, startBar, endBar)` returning (start, duration, pitch, velocity) sorted by start then pitch for notes starting in [startBar, endBar); a helper `regen(c, tracks, seed, contextAware)` calling `edit::regenerateRegion` on a copy for bars [4, 8)

## Phase 3: User Story 1 - rename keeps the notes (P1)

**Independent test**: `backlog.mg_3051.ac01_renamed_track_same_notes`.

- [X] T003 [US1] Mode `rename`: for seed 7, compare the bass fresh notes of the original song with (a) the bass renamed "Low end", (b) the bass renamed and section "Verse" renamed "Verse 1", (c) case (a) with `contextAware = true`, (d) bass and drums swapping names, with the bass then renamed "low end" (case only); all four equal the original; also a request for {bass, drums} with only the bass renamed leaves both tracks' fresh notes equal to the unrenamed request (spec US1 scenario 2); print `regen_isolation_check: OK rename`

## Phase 4: User Story 2 - only an explicit reseed changes the notes (P1)

**Independent test**: `backlog.mg_3051.ac01_explicit_reseed_changes_notes`.

- [X] T004 [US2] Mode `reseed`: seeds 7 and 8 give bass fresh notes that differ in at least one note (fail with "reseed case vacuous: seeds 7 and 8 gave equal notes" otherwise); seed 7 again equals the first result; in the basic arm the bass fresh notes of a request for {bass} equal those of a request for {bass, drums}; print `regen_isolation_check: OK reseed`

## Phase 5: Planted rejection

- [X] T005 Mode `planted`: a test-local `regenNameKeyed(c, track, seed)` calling `regenerateRegion` with `seed ^ fnv1a(track.name)`; the oracle `renameStable(f)` (fresh notes equal across the rename of case (a)) returns false for it and true for `regen`; print `regen_isolation_check: OK planted`
- [X] T006 Register in tests/regen_scope.cmake: `mg_test_program(mg_core_tests regen_isolation_check core_standalone/regen_isolation_check.cpp)`, link mg_core, `mg_apply_flags`, and `backlog.mg_3051.ac01_renamed_track_same_notes` (rename), `backlog.mg_3051.ac01_explicit_reseed_changes_notes` (reseed), `backlog.mg_3051.ac01_planted_name_keyed_stream_rejected` (planted), each with PASS_REGULAR_EXPRESSION `regen_isolation_check: OK <mode>`

## Phase 6: Findings and polish

- [X] T007 If a case of T003 or T004 fails because a name enters the notes, fix src/generators/edit.cpp so the stream and strategy inputs use the track id only, keep stored projects unchanged, and record the finding in the commit message; otherwise change no product code
- [X] T008 Add an honesty-reasons entry for the new driver program and core-step-dropped rows if the core filter drops the tests (2026-12-25: the three rows are in tests/governance/gate_core_step/core-step-dropped-tests.tsv:625-627; no honesty entry is needed: governance.r6_test_honesty Passed without one in gate 4c, run 20261225T034316Z, as the outside converge T011 allows)
- [X] T009 Re-configure, build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3051\.|^core\.regen_scope"` (2026-12-24, slot-6 at c93af93fd8: the three backlog.mg_3051.ac01_* cases, core.regen_scope_oracle and core.regen_scope_standalone Passed, C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log; T007: no case failed, no product code changed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Parallel opportunities

None: one test file.

## Implementation strategy

MVP: the three modes in one program; product code only on a finding (T007).

## Gate 4c review (2026-12-25)

- T008 open: tests/r6/end_user_paths/honesty-reasons.json has no entry for regen_isolation_check. governance.r6_test_honesty passed in gate 4c without one, so a reader may judge the entry unneeded, but the task as written is not done. Settled later the same day: see T008.

## Phase 7: Outside converge (2026-12-25, outside reader, research; 76397bbd15): GAPS

- [X] T010 (2026-12-30: backlog.mg_3051.ac01_* 3 of 3 Passed at 1f8ed4413d, C:/GIT/MidiGenesis-tmp/closeout/g22-a-core-green-1f8ed4413d.log) In regen_isolation_check.cpp, make `regen()` fail the case when regenerateRegion refuses (today it prints and returns the unregenerated copy). Then show that case (c) (context arm) and the drums half of the two-track case really regenerate: their fresh notes differ from the original notes, or seed 8 differs (FR-001, SC-001)
- [x] T012 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: test_mcp_generators no. 1343 Passed, slot applyContextSurvivesRenames) Add a user-path test through MCP `generator.apply` (context on), with the track and the section renamed between two calls, comparing the candidates' fresh notes
