# Tasks: A plan that ends exactly on a cue time (MG-2339)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 372, 427, 877 and 5362 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Feature CTest regex**: `^backlog\.r8_066\.ac01$` (targeted with `^mgl\.` and `^cli\.mgl`)
**Planted faults** (each must make the test fail, then be reverted):
- PF-1: the timeline ignores `cueSeconds` (MG-152 behaviour) -> the end is 40 s, not 42.5 s.
- PF-2: the fit tempo is placed at bar 1 instead of the last section -> earlier sections' times change.
- PF-3: the 15% bound check is removed -> the unreachable fixture compiles.

## Phase 1: Setup

- [x] T001 (gate 32; night B3) Create tests/core_standalone/mg2339_cue_check.cpp (prints `mg2339_cue_check: OK`) with inline plans: intro 4 / verse 8 / chorus 8 at 120 BPM 4/4 with `CUE 42.5 SECONDS`; the same without CUE; an unreachable cue (60 SECONDS); a cue before the last section's start; a last section with an inner TEMPO change. Register `backlog.r8_066.ac01` in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION, TIMEOUT 300); add core-step and honesty entries if required.

## Phase 2: Foundational

- [x] T002 (gate 32; night B3) Add `std::optional<double> cueSeconds; SourceLocation cueLoc;` to `Document` in include/midigenesis/mgl/ast.h ("0 < x <= 3600, at most 3 decimals, once per plan").
- [x] T003 (gate 32; night B3) Parse `CUE <number> SECONDS` (once, before the first SECTION) in src/mgl/parser.cpp (and the keyword in src/mgl/lexer.cpp if keywords are listed there); a second CUE or a CUE after a SECTION is a parse error with a hint.
- [x] T004 (gate 32; night B3) [P] Read/write `"cue_seconds"` in src/mgl/ast_json.cpp (written only when set) and format `CUE 42.5 SECONDS` after the TEMPO lines in src/mgl/format.cpp.
- [x] T005 (gate 32; night B3) [P] Range check in src/mgl/semantic.cpp with the existing `range(...)` helper (`mgl.sem.range`, path `/cue_seconds`).

## Phase 3: User Story 1 - end on the cue (P1)

- [x] T006 (gate 32; night B3) [US1] In src/mgl/timeline.cpp (the "Tempos." block) compute the fit per plan.md "Fit rule" and insert one tempo at the last section's first bar, rounded to whole microseconds per quarter; refuse with `mgl.cue.unreachable` (path `/cue_seconds`, message and hint per contracts/mgl-cue.md) when cue <= S, T outside 20..400 BPM or |T/T0 - 1| > 0.15.
- [x] T007 (gate 32; night B3) [US1] In src/mgl/preview.cpp add, for cue plans only, `start_seconds`/`end_seconds` (3 decimals) per section and the `cue` object {seconds, end_seconds, tempo_bpm, bar}.
- [x] T008 (gate 32; night B3) [US1] Add `/cue_seconds` to src/mgl/direction_effects.cpp like the `/arrange` entry.
- [x] T009 [US1] Register `mgl.cue.unreachable` in resources/mgl/diagnostics.json (stage time, severity error, rule cue) and the statement in docs/mgl/mgl-1.schema.json and docs/mgl/grammar/mgl-1.grammar.json (and docs/mgl/grammar/mgl-1.ebnf, see T011).
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): diagnostics.json registers it with stage "value", not "time".
- [x] T010 [US1] Write the check: compile the cue plan, export SMF with the existing writer, rebuild the tempo map from the file and assert the last section's end is within 1 ms of 42.5 s, bar counts unchanged, earlier sections' start/end times unchanged, one added tempo at bar 13; the no-cue plan's text, JSON, format, compiled SMF and inspect JSON equal the pre-feature goldens; the unreachable and before-start plans are refused with `mgl.cue.unreachable` naming the tempo and a bar count; the inner-tempo plan fits by rescaling only up to that change, and a variant whose later tempo makes the fit
  impossible is refused with `mgl.cue.unreachable`. Plant PF-1..PF-3, see each fail, revert.
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): Songs without CUE are held by core.r6_mgl_version_corpus and the cli.mgl_* goldens, not by this program.
  Note (2026-12-31): the planted faults PF-1 to PF-3 aren't needed by decision 494, since a cue time is none of its five areas (money, keys, consent, privacy, lost work). A test or a reader's judgement is enough.

## Phase 4: Polish

- [x] T011 (gate 32; night B3) Document CUE in docs/mgl/grammar/mgl-1.ebnf and docs/mgl/grammar/versioning.md (beside ARRANGE ENERGY) and regenerate the interface index if the governance check requires it.
- [x] T012 (gate 32; night B3) Run `ctest --preset agent-ninja-release -R "^backlog\.r8_066\.ac01$|^mgl\.|^cli\.mgl|^governance\.(interface_index|r6_test_honesty)$" -j 8 --timeout 900` through the test token.

## Dependencies

T001-T005 first (T004, T005 parallel), then T006-T009 (T007, T008, T009 parallel after T006), T010, T011-T012.

## Implementation strategy

Single story; MVP is the whole feature (about 2.5 h).

## Phase 5: Convergence

- [x] T013 (gate 38, run 20261231T112840Z at 61ca852466: backlog.r8_066.ac01 Passed; independent reader: yes, mg2339_cue.cmake:56-62, :69-87 through the real command, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add a gated (tier_gate) CLI test that runs `midigenesis mgl inspect` on the cue fixture and checks each section's start_seconds/end_seconds and the `cue` object, and that a plan without CUE has neither, per FR-004 (partial)
