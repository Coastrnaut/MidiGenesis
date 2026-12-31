# Tasks: A cadence goal is checked when the chords are given by name (MG-4137)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cadence-reading.md
**Tests**: requested by the ledger (each AC on the user's way, with its planted fault).

## Phase 1: Setup

- [X] T001 (recorded in tests/fixtures/mgl/mg4137/base-hashes.tsv with the gated fb5dd0b012 programs; compared by the CLI test) Record the before-hashes of the notes of the 21 tracked plans with a goal (research R5), made with the read-only drop build-proto-37b6567bed `mgl compile`, as a table in tests/core_standalone/mg4137_cadence_names_check.cpp

## Phase 2: Foundational

- [X] T002 Add `Cadence classifyCadence(const RomanChord&, const RomanChord&)` and `std::optional<RomanChord> romanOfChord(const Chord&, const KeySignature&)` to include/midigenesis/theory/theory.h
- [X] T003 In src/theory/harmony.cpp move today's rule (l.104-110) into the RomanChord overload unchanged, make the string overload parse and delegate, and add romanOfChord (scale chosen as romanToChord does; minor rel 11 with dim/dim7/m7b5 = degree 7; off-scale -> nullopt)
- [X] T004 Add `struct CadenceReading { bool checked; std::string type, reason; }` and `CadenceReading readCadence(const std::string& prev, const std::string& last, const std::optional<KeySpec>& key)` to include/midigenesis/mgl/harmony.h and src/mgl/harmony.cpp (numerals via parseRoman, names via parseChordSymbol + romanOfChord; reasons "<chord> cannot be read in <Tonic mode>", "there is no key")

## Phase 3: User Story 1 - wrong goal by name is caught (P1)

- [X] T005 [US1] Replace the numeral-only skip in checkHarmony (src/mgl/harmony.cpp cadence block) with readCadence on the key at the goal bar; same `mgl.harm.cadence_mismatch` message and hint; unparseable chords skip as today
- [X] T006 [P] [US1] Check `ac01` in tests/core_standalone/mg4137_cadence_names_check.cpp: named and numeral Dm-F / ii-IV AUTHENTIC give the same code and message form in validate and directionEffects (ok=false, same diagnostic); planted: a numerals-only reading copied from fb5dd0b012 leaves the named plan unrefused and the assertion catches it

## Phase 4: User Story 2 - right goal by name passes (P1)

- [X] T007 [P] [US2] Check `ac02`: the five right named cadences and a MODULATE case pass; planted: reading names in the starting key instead of the key in force refuses the modulated plan

## Phase 5: User Story 3 - unreadable chord is named (P2)

- [X] T008 [US3] Extend HeardCadence with `goal` and `goalReason` in include/midigenesis/mgl/direction_effects.h; in src/mgl/direction_effects.cpp hearCadences reads the goal from the evidence (approach/arrival text, evidence key) with readCadence; confirmed = goal met and heard same; text `: goal not checked (<reason>)`; JSON `goal`, `goal_reason`
- [X] T009 [P] [US3] Check `ac03`: Bb-C AUTHENTIC in C major, a named cadence with no key, and a cadence with no chord before it are named not checked in text and JSON and never "as planned"; planted: today's confirmed rule (heard chords only) says "as planned"

## Phase 6: User Story 4 - committed plans keep their notes (P1)

- [X] T010 [US4] Check `ac04`: compile the 21 plans (explicit list, no glob), no cadence_mismatch, note hash equals the T001 table; planted: one plan's chord moved changes the hash and is caught
- [X] T011 [US1] CLI script tests/cli/mg4137_cadence_names.cmake: `mgl validate` on the named wrong plan exits as an error with the finding; the right plans exit 0; `mgl effects` and `--json` show not checked for Bb-C
- [X] T012 Register `mg4137_cadence_names_check` (ac01..ac04) in tests/mgl/CMakeLists.txt and `cli.mg4137_cadence_names` in tests/cli/CMakeLists.txt

## Phase 7: Polish

- [X] T013 (none needed: ac07 cadences all have an approach chord; the MG-152 Qt case and the coverage text changed) Update existing goldens that read the effects text or JSON for a cadence without an approach chord (tests/core_standalone/direction_effects_check.cpp) only where FR-008 changes them; report each change
- [X] T014 (2026-12-30, from the log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: all tests of the feature Passed; the log is the run of the product guards) (waited for the combined build a77082abc298e8674) Build only my targets through the token after the gate (`midigenesis mg4137_cadence_names_check direction_effects_check`), run `-R "mg4137|r8_366|mgl_tension_cadence|harmony"` through the test pool
- [x] T015 (2026-12-30; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, second part, sha256 e1ab6dd818, read at 7d63e7d777, his two line numbers are in; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt: converge.md, last section, read at b40115a3d4) Converge: FR/SC/AC table with code line and assertion in specs/4137-mg-4137-cadence-checked-with-chord-names/converge.md

## Dependencies

T002-T004 before all stories. US1 (T005) before US2/US4 checks run. T008 before T009/T011. T001 before T010.

## Parallel

T006, T007, T009 are cases in one file; write them together after T004.

## MVP

US1 (T002-T006): the named wrong goal is refused.
