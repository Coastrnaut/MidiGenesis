# Tasks: MGL plan guards — silent spans, precondition parity, brief pre-check, phrase-end report (MG-1966)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 877, 4629 and 5377 to 5382 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: Design documents from `specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: requested by the ledger acceptance (one CTest per AC).

**Feature CTest regex**:
`^(mgl\.(silent_span|precondition_parity|phrase_end_report)|ai\.plan_brief_precheck|cli\.mgl_(phrase_ends|validate_brief_values))$`
plus, for the touched areas, `^(cli\.mgl_|mcp\.)` and `^governance\.(interface_index|r6_test_honesty)$`.

**Planted faults** (each must make its test fail; run once by hand before the final commit, then reverted):
- F1 (US1): count any sounding note instead of note starts → `mgl.silent_span` fails (span with only a held note).
- F2 (US1): start spans at the pickup bar → `mgl.silent_span` fails (planted silence 9-16 not flagged).
- F3 (US2): parity path lints with `engineCells` false → `mgl.precondition_parity` fails (short-section plan).
- F4 (US3): compare keys by text → `ai.plan_brief_precheck` fails ("A aeolian" vs "A minor" reported).
- F5 (US3): AI flow adopts the plan key when the brief stated one → `ai.plan_brief_precheck` fails (song key).
- F6 (US4): `long_note` ignores "next note shorter" → `mgl.phrase_end_report` fails (run of half notes).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the fixture folder tests/fixtures/mgl/mg1966/ with planted plans: silent_9_16.mgl (16+ bars, all tracks rest in bars 9-16), held_9_16.mgl (one note held from bar 8 through 16), one_onset_12.mgl (a note starts in bar 12), short_12.mgl (12 bars, 9-12 silent), pickup_silent.mgl (pickup bar, then silence in bars 9-16)
- [X] T002 [P] Create brief fixtures tests/fixtures/mgl/mg1966/brief_d_minor.json (composer brief, prompt "a song in D minor", tempo 90, meter 3/4), brief_none.json (no key, tempo or meter) and plans c_major.mgl, a_aeolian.mgl (KEY A aeolian) with brief_a_minor.json
- [X] T003 [P] Create phrase fixtures tests/fixtures/mgl/mg1966/two_phrases.mgl (phrase 1 ends on a 2-beat note followed by a quarter note over V-I; phrase 2 ends on an eighth note over V) and half_notes.mgl (a run of half notes)

## Phase 2: Foundational

- [X] T004 Create the check program tests/mgl/guard_part1_check.cpp (cases silent_span, precondition_parity, plan_brief_precheck, phrase_end_report; prints "guard_part1_check <case>: OK") and register it in tests/mgl/CMakeLists.txt with `mg_test_program(mg_core_tests guard_part1_check ...)`, linking mg_core only, each test with PASS_REGULAR_EXPRESSION and TIMEOUT 300
- [X] T005 Add the honesty entry for guard_part1_check to tests/r6/end_user_paths/honesty-reasons.json and rows for the new test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them

## Phase 3: User Story 1 - A long silence is named (P1) MVP

**Independent test**: `mgl.silent_span`

- [X] T006 [US1] Write case silent_span in tests/mgl/guard_part1_check.cpp: silent_9_16 gives exactly one `song.silent_span` with bar 9 and `countsApart` false; held_9_16 gives one flag (only onsets count); one_onset_12 and short_12 give none; pickup_silent flags bars 9-16 of the bar map; a song with no notes gives only `song.no_notes`; a song with 40 silent spans gives 32 flags and the summary text
- [X] T007 [US1] Add `kFlagSilentSpan = "song.silent_span"` to include/midigenesis/mgl/song_flags.h and `addSilentSpans` to src/mgl/song_flags.cpp after `addEmptySections` (aligned groups of 8 full bars from bar 1 of the bar map, pickup excluded, message "bars A-B: no note starts on any track", `bar` = A, at most `kMaxFlagsPerCode`)
- [x] T008 (gate 32; night B3) [US1] Update `songFlagsSchema()` in src/mgl/song_flags.cpp (description names the silent-span hint; maxItems 129) and regenerate the MCP tool-schema goldens with cmake/goldens_update.cmake (class mcp) and the interface index (tests/governance/interface_index/interface_index.cmake MODE=write, then MODE=check "0 defects")

## Phase 4: User Story 2 - Lint and compile agree on engine preconditions (P1)

**Independent test**: `mgl.precondition_parity`

- [X] T009 [P] [US2] Write tests/fixtures/mgl/mg1966/parity-manifest.txt listing the guide example plans, every `.mgl` under tests/fixtures/mgl (relative paths, sorted) and planted limit plans tests/fixtures/mgl/mg1966/limit_*.mgl (one short section, one narrow register, one odd metre per engine family named in tests/resources/generated/reference/catalog/engine-limits.md)
- [X] T010 [US2] Write case precondition_parity in tests/mgl/guard_part1_check.cpp: for each manifest plan, `mgl::checkPlan` plus `lintPlan` with `engineCells = true`; when both have no error, compile with seeds 1-4 (engine fallback off) and fail on any `mgl.compile.engine_failed`, naming plan, seed, track and section; each limit plan must fail validation with `lint.engine.precondition` or `lint.register.engine_minimum`
- [X] T011 [US2] Close every gap the case finds in src/mgl/lint.cpp (a finding before compile; compile unchanged); record each closed gap in specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2/research.md

## Phase 5: User Story 3 - Plan checked against the brief before any notes (P2)

**Independent test**: `ai.plan_brief_precheck`, `cli.mgl_validate_brief_values`

- [X] T012 [US3] Add `struct BriefValues` and the overload `checkPlanAgainstBrief(const Document&, const BriefValues&)` to include/midigenesis/mgl/semantic.h and src/mgl/semantic.cpp; the genre-only overload forwards to it with only genre set so MG-1959 output is unchanged; key equality by tonic pitch class and mode family (major = ionian, minor = aeolian); tempo within 0.5 BPM; first METER exact; notes only when the plan states the value and the brief does not
- [X] T013 [US3] Register the six codes `mgl.sem.brief_key_mismatch`, `mgl.sem.brief_tempo_mismatch`, `mgl.sem.brief_metre_mismatch` (error) and `mgl.sem.brief_no_key`, `mgl.sem.brief_no_tempo`, `mgl.sem.brief_no_metre` (note) in src/mgl/diagnostic_registry.cpp under kBrief
- [X] T014 [US3] Add `briefValues(path)` to src/cli/brief_options.cpp (genre as `briefGenre`; key from `hints.key` or `ai::statedKeysInPrompt` of the composer brief prompt; tempo and meter from the composer brief) and use it in `cmdValidate` in src/cli/mgl_cli.cpp
- [X] T015 [US3] Add `kDivergenceKey = "key"` to include/midigenesis/orchestration/llm_song_plan.h and, in src/orchestration/llm_song_plan.cpp, push a key divergence through `compareValue` beside tempo and metre when the brief states a key and the plan's KEY differs (same equality); extend `acceptPlanValueFields`, `adoptPlanValue`, `planValueFits`, `usesPlanValue` and `divergenceText` for `key`; the accept-field error text lists "tempo, meter, key"
- [X] T016 [US3] Write case plan_brief_precheck in tests/mgl/guard_part1_check.cpp with a planted planner reply (scripted mock, no provider): brief D minor + plan C major gives a key divergence, the draft keeps D minor and the song generated with default decisions has key D minor; with accept `key` it is C major; A aeolian against A minor gives no divergence; brief_none gives the nobody-chose path (MG-1280); `checkPlanAgainstBrief` gives each of the six codes on its planted input
- [X] T017 [US3] Register `cli.mgl_validate_brief_values` in tests/mgl/CMakeLists.txt with `mg_mgl_cli(validate_brief_values 5 "mgl|validate|<c_major.mgl>|--brief|<brief_d_minor.json>" "-DREGEX=mgl.sem.brief_key_mismatch")`

## Phase 6: User Story 4 - Each phrase end is described (P3)

**Independent test**: `mgl.phrase_end_report`, `cli.mgl_phrase_ends`

- [X] T018 [P] [US4] Create include/midigenesis/mgl/phrase_ends.h (`struct PhraseFlag {bool value; std::string reason;}`, `struct PhraseEnd {section, bar, beat, track, phrase, longNote, arrival}`, `phraseEnds(const Document&, const Composition&)`, `phraseEndsJson` with schema `mg.phrase_ends/1` and the `sources` list from contracts/phrase-ends.md)
- [X] T019 [US4] Implement src/mgl/phrase_ends.cpp: placements from `SectionOverride::theme` and `TrackStmt::theme` naming a PHRASE, period from `resolveMotifs(...).phrases` note lengths, section ends for sections without a phrase; `long_note` (>= 1.25 beats, next note shorter or none), `arrival` (tonic root at the boundary, or dominant root then tonic root across it) from `Composition::chords`; re-run `cmake --preset windows-msvc-ninja` so the glob picks it up
- [X] T020 [US4] Add the subcommand `phrase-ends` to src/cli/mgl_cli.cpp (text lines per contract, `--json`; exit 0 when the plan compiles, else the compile's exit code) and to the CLI usage text
- [X] T021 [US4] Write case phrase_end_report in tests/mgl/guard_part1_check.cpp (two_phrases: first end both true, second both false; half_notes: long_note false where the next note is equal; a song-end boundary with no next note; a track silent at the boundary gives reason "no note") and register `cli.mgl_phrase_ends` with `mg_mgl_cli(phrase_ends 0 "mgl|phrase-ends|<two_phrases.mgl>|--json" "-DREGEX=mg.phrase_ends/1")`

## Phase 7: Polish

- [x] T022 (gate 32; night B3) Regenerate the interface index for the new CLI command and schema literal `mg.phrase_ends/1` (MODE=write, commit tests/resources/generated/reference/interfaces/interface-index.json, MODE=check "0 defects")
- [x] T023 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5399 to 5402 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run each planted fault F1-F6 once, record the failing test in research.md, revert (the six for today's code: C:/GIT/MidiGenesis-tmp/spec-handover/nf3-plants-2026-12-30/planted-1966-F1-held-note-counts, -F2-spans-from-pickup, -F3-parity-without-cells, -F4-keys-by-text, -F5-plan-key-adopted, -F6-next-note-ignored, each .patch)
- [x] T024 (gate 32; night B3) Run the feature regex and the touched-area tests (`^(cli\.mgl_|mcp\.)`, `^governance\.(interface_index|r6_test_honesty)$`) through the test token; old `.mgl` goldens unchanged

## Dependencies

- Phase 1-2 before all stories. US1, US2, US3, US4 are independent of each other (disjoint functions; all add cases to one check file, so edits to tests/mgl/guard_part1_check.cpp are serialized).
- T008 after T007; T013-T014 after T012; T016 after T015; T020-T021 after T019; T022 after T020.

## Parallel examples

- T002, T003 with T001. T009 with T006-T008. T018 with US2/US3 work.

## Implementation strategy

MVP is US1 (silent span) plus US2 (parity), the two P1 stories; US3 and US4 follow, and are the proposed split ids.

## Phase 8: Convergence

- [x] T025 (gate 38, run 20261231T112840Z at 61ca852466: core.studio_song_accept_plan_value Passed; independent reader: yes, accept_plan_value_check.cpp:255-274, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Extend ai.plan_brief_precheck (or a studio song test) to generate the song with the default decision and read its key (D minor), and with `--accept-plan-value key` (C major), through the studio route (src/cli/studio/studio_song.cpp:422 or src/gui/ai_song_flow.cpp:466); today the test checks only the draft's key per US3/AC1, SC-003 (partial)
- [x] T026 (gate 38, run 20261231T112840Z at 61ca852466: cli.mgl_validate_brief_tempo and cli.mgl_validate_brief_metre Passed; independent reader: yes, tests/mgl/CMakeLists.txt:965-966, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Register CLI cases for `mgl validate PLAN --brief BRIEF` with a tempo and a metre contradiction (exit 5, `mgl.sem.brief_tempo_mismatch` / `mgl.sem.brief_metre_mismatch`); only the key case cli.mgl_validate_brief_values is registered per SC-003, US3/AC3 (partial)
