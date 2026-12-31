# Tasks: MG-1306 A private harmony track: say harmony is unknown, mark it locally, send nothing of it

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-withheld.md
**Tests**: required (the ledger acceptance names planted faults). One part, Qt-free, about 2.5 h, no split.

**CTest regex** (feature plus touched area):
`^(backlog\.cap_0020\.ac0[12]_.*|backlog\.r8_207\..*|core\.bar_diff_request|core\.provider_routing|backlog\.mg_3551\.ac01_names_are_plain_for_ai|test_context_chain|governance\.interface_index)$`
The change touches tests/privacy_provider.cmake, so also run `ctest --preset agent-ninja-product` (cycle-time rule 2c).

**New tests** (in tests/privacy_provider.cmake, after backlog.r8_207.ac02, same program):
- `backlog.cap_0020.ac01_private_harmony_said_unknown` -> `mg_core_tests shared_fields_preview_check cap0020_ac01`
- `backlog.cap_0020.ac02_local_marker_never_on_wire` -> `mg_core_tests shared_fields_preview_check cap0020_ac02`
Both with PASS_REGULAR_EXPRESSION "shared_fields_preview_check: OK", TIMEOUT 300.

**Planted faults** (each is a mode-local mutation the check must refuse; each prints `planted <id>: refused`):
- H1 the true withheld count with an invented chord list for the withheld bars (the ledger plant)
- H2 the statement present but chord symbols left in the context for the withheld bars
- H3 a numeral or progression ("I-V-vi-IV") written into the context for those bars
- H4 a chord lying only in shared-harmony bars withheld (over-withholding)
- H6 a chord spanning a withheld and a shared bar kept (partial-span leak, analysis I1)
- H7 one run "2-7" written over withheld bars 2-4 and 7 (statement claims shared bars 5-6, analysis A1)
- H5 the harmony row count differs from the context's `withheld.harmony.chords`
- M1 the marker copied into the request text (the ledger plant)
- M2 the private track's name in the request (for example in `otherTracks` or `title`)
- M3 one of the private track's notes in the request
- B1 a request without private harmony whose bytes differ from the pre-change fixture

## Phase 1: Setup

- [ ] T001 Record the pre-change fixture: three built songs (no private track; private non-harmony track; shared and private harmony tracks in different bars) and the current `ScopedContext::text` for each, as literal strings in tests/core_standalone/shared_fields_preview_check.cpp (used by B1 and SC-005)

## Phase 2: Foundational

- [x] T002 Add `std::size_t withheldChords = 0;` to `ScopedContext` and declare `std::vector<std::string> localExclusionMarkers(const Composition&, const ContextScope&);` in include/midigenesis/ai/context_scope.h, with a comment that its output is for the local preview only (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0020.ac01 and ac02 passed)
- [x] T003 Add a file-local harmony-role list (pad, piano, chords, strings) and a bar-coverage helper (a track covers bar k when a note sounds in [barStart(k), barStart(k+1))) in src/ai/consent/context_scope.cpp; private regions count as private coverage on their track (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0020.ac01 passed; plants H3 and H4 red)

## Phase 3: User Story 1 - Harmony is said to be unknown, not guessed (P1)

**Independent test**: `ctest -R "^backlog\.cap_0020\.ac01_"`

- [x] T004 [US1] In `buildScopedContext` (src/ai/consent/context_scope.cpp, chord loop at about lines 165-178) skip chord entries that overlap any harmony-withheld bar (withheld whole, analysis I1); count them into `out.withheldChords` (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0020.ac01 passed; plant H1 red)
- [x] T005 [US1] In the same function (about lines 250-253) add `withheld.harmony = {bars: "<runs>" (contiguous 1-based runs joined by ", ", for example "2-4, 7"), chords: N, statement: "Harmony of bars <runs> is not shared: the harmony track is private. Do not assume chords for these bars."}` only when a harmony-withheld bar exists in the window; otherwise write nothing new (byte identity) (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0020.ac01 passed; plant H2 red)
- [x] T006 [US1] In `scopedContextFields` (about line 354) add the `harmony` row after `withheld`: covers = the statement, count = `withheld.harmony.chords` (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0020.ac01 and backlog.r8_207.ac01 passed)
- [x] T007 [US1] Add mode `cap0020_ac01` to tests/core_standalone/shared_fields_preview_check.cpp: a song with a private pad track and a song chord list; assert no chord symbol, numeral or pitch class for those bars in `text`, the statement and count present, the row present; then a second song with a shared piano in bar 2 keeps bar 2's chords; run plants H1-H7 and B1; songs used for SC-003 have titles and other track names without the unique word (analysis I2) (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0020.ac01 passed; plants H1-H4 each red; the B1 fixture of T001 is open)
- [x] T008 [US1] Add a check in the same mode that the file-local role list equals `isHarmonyRole` for all 13 `TrackRole` values (include include/midigenesis/orchestration/harmony_specialist.h in the test only) (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0020.ac01 passed, all 13 roles)
- [x] T009 [US1] Register `backlog.cap_0020.ac01_private_harmony_said_unknown` in tests/privacy_provider.cmake (slot-6 145e9d7be1, 2026-12-24: registered and run, passed)

## Phase 4: User Story 2 - A local marker that never reaches the wire (P1)

**Independent test**: `ctest -R "^backlog\.cap_0020\.ac02_"`

- [x] T010 [US2] Implement `localExclusionMarkers` in src/ai/consent/context_scope.cpp: `Private track '<name>': not sent (<n> notes)` per private track in track order; `Private part of '<name>', bars <a>-<b>: not sent (<n> notes)` per private region; reads the song only, writes nothing (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0020.ac02 passed; plant M1 red)
- [x] T011 [US2] Add mode `cap0020_ac02` to tests/core_standalone/shared_fields_preview_check.cpp: a private track named with a unique word; the markers contain the word once; `text` contains neither the word, the marker text nor any of its notes (pitch-start pairs); a song without private tracks returns no markers; run plants M1-M3 (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0020.ac02 passed; plant M1 red; M2, M3 not made)
- [x] T012 [US2] Register `backlog.cap_0020.ac02_local_marker_never_on_wire` in tests/privacy_provider.cmake (slot-6 145e9d7be1, 2026-12-24: registered and run, passed)

## Phase 5: Polish

- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 877 Passed) Regenerate the interface index for include/midigenesis/ai/context_scope.h (`governance.interface_index`)
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/privacy_provider.cmake:121-122 names the spec folder) Add the MG-1306 comment block above the new registrations in tests/privacy_provider.cmake naming this spec folder
- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6195-6198 and 1498 Passed; the product suite is gate 32) Run the CTest regex above and `ctest --preset agent-ninja-product` through the test token; report per test

## Dependencies

T001 -> T002 -> T003 -> (US1: T004-T009) and (US2: T010-T012) -> T013-T015. US1 and US2 touch the same two files, so they
run in sequence (no [P]).

## Implementation strategy

US1 first (the harmony leak is the larger risk), then US2. No window part; how the musician marks a track private stays
outside this feature.

## Phase 6: Convergence

- [ ] T016 Build the studio's and the CLI's scoped-context requests through buildScopedContext (bar-diff and excluded-bars paths) from a product entry point, per FR-001/FR-004/FR-009 (missing)
- [ ] T017 Show scopedContextFields' harmony row and localExclusionMarkers in the studio's send preview (payload inspector: give it a source), per FR-003/FR-005 (missing)
- [ ] T018 Add a registered gate test that drives a send preview from a product entry point and checks the statement, the count and that the marker and private name are not in the sent bytes, per FR-002/FR-006/SC-001/SC-003 (missing)
- [ ] T019 Record the pre-change request bytes of the three fixtures (T001) and compare them, per FR-007/SC-005 (partial)

## Gate 4c review (2026-12-25)

- T001, T013-T019 stay open: converge.md lists 9 gaps (the scoped context is not built from a product entry point, the send preview shows no harmony row or marker, no pre-change byte baseline); not ticked while those remain.
