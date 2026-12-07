# Tasks: sep/1 voice separation in the realised-notes cadence checker (MG-890, seam deviation 3)

**Input**: Design documents from `specs/890-mg-890-sep-1-voice-separation-in-the-realised-notes/` (spec.md, plan.md,
research.md, data-model.md, contracts/cadence-sep1.md, contracts/seam-deviation-3.md, quickstart.md)

**Tests**: required (spec FR-018, FR-019; constitution V, test-first).

**Hard rule**: T001 is the owner's approval of seam deviation 3. It stays unticked until the owner approves. No later
task may start before T001 is ticked, and no code file of the measure may change before T005 is committed. Until
deviation 3 is recorded, nobody runs any seam, cadence, key-estimate or analyze command on boundary-aware output
(MG-760, MG-766) of the R6-004 songs or on any E17 variant (research conditions 2 and 3; MG-891 condition 5).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Approval gate and setup

- [x] T001 Implement only after the owner approves seam deviation 3: record the owner's words, the date and where they were given in specs/890-mg-890-sep-1-voice-separation-in-the-realised-notes/tasks.md (this line) when it happens; never tick on an agent's or the lead's say-so (contracts/seam-deviation-3.md is the text the owner approves) — DONE: owner approval 'Approve deviation 3', typed directly to the lead on 2026-12-06 at 19:14Z (14:14 EST), relayed verbatim to this agent by the lead
- [x] T002 If the approval (T001) comes after 2026-12-07T17:50Z, obtain research's rescan of the interval since the audit cut-off and note its research/paper commit in specs/890-mg-890-sep-1-voice-separation-in-the-realised-notes/tasks.md before T005 (research condition 5); otherwise note "within one day of the cut-off" — DONE: approval at 2026-12-06T19:14Z, within one day of the cut-off; no rescan
- [x] T003 `git merge main` in the build slot (needs MG-885 merged: deviation 2 is the chain predecessor; note whether MG-877 has landed with a sep/1 helper) and commit the merge at once — DONE: main ac0551b4d merged into feat/mg-877-890-checkers-v2 (MG-885 present; MG-877 on this branch provides the sep/1 helper include/midigenesis/theory/preprocess_v2.h, same line rule as R-890-1)
- [x] T004 Read the current deviation 2 `new` hash and code map in docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json on the merged tree; this is deviation 3's `old` — DONE: deviation 2 new e4eceb151c429282057c0383a53d8635f60749a3a90ed7b81d7baa2f256e6333

## Phase 2: Foundational — deviation 3 recorded before any code (blocks all stories)

- [x] T005 In ONE commit before any code change: (a) edit docs/lab/engineering/rounds/round6/contracts/seam-metrics.md with the four facts of contracts/seam-deviation-3.md (cadence row, cadence theory paragraph, consumer rule, report fields); (b) append deviation 3 to docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json with `date`, `recorded_utc`, `reason` (citing research/paper f78d630db and the ~2026-12-06T17:50Z cut-off, plus the T002 rescan commit if any), `old` (T004), `new` (sha256 of the edited seam-metrics.md), `e17_reference` "docs/lab/paper/v2/deviation-log.md (...)" and `approved_by` "owner, <T001 date>: <owner words>; research no-peek audit research/paper f78d630db, cut-off about 2026-12-06T17:50Z" — no `code` map yet; (c) in tests/r6/seams/seam_contract_frozen.cmake change the MG-885 pin `NOT _ndev EQUAL 2` to 3 and add the planted case "real record with only deviation 3's owner approval replaced fails against MG-760's start 2026-12-06T06:25:12Z"; (d) raise the self-test count in the PASS_REGULAR_EXPRESSION of governance.r6_seam_contract_frozen in tests/governance/CMakeLists.txt by one — DONE in the deviation 3 commit (recorded_utc 2026-12-06T19:21:05Z; new d170f6b5a782211b29b4d28aceef00be2bce72e70f28773f223157a50490eea4)
- [x] T006 Run `ctest --preset agent-ninja-release -R "^governance\.r6_seam_contract_frozen$"` (re-run `cmake --preset` first, the governance CMakeLists changed) on the T005 commit: the chain frozen -> 1 -> 2 -> 3 passes with deviation 2's code map on unchanged code — DONE: cmake -P seam_contract_frozen.cmake on the T005 tree: OK (54 self-test cases), 9 code files match deviation 2's map
- [x] T007 Send the lead the T005 commit sha and its recorded_utc (research checks its tool logs against it); from here on boundary-aware output may be measured only as E17's registered runs allow (T005 f52a6ab0e, recorded_utc 2026-12-06T19:21:05Z, in the final report to the lead)

## Phase 3: User Story 2 — line assignment follows V7 (P1) — tests first

**Goal**: the separation step itself. **Independent test**: micro-fixtures in core.r6_theory_cadence_sep1.

- [x] T008 [US2] Create tests/r6/theory/cadence/cadence_sep1_check.cpp (program r6_theory_cadence_sep1_check, same arguments as the MG-753 trio) with hand-derived line-assignment cases from the V7 text: held C5 whole + E4, G4 quarters at beat 1 + A5 at beat 3 (C5 line 1 ending at A5's onset, G4 line 2, E4 line 3, A5 line 1); equal pitches struck together (note-list order, R-890-1); a thinning chord (line 3 rests); a non-overlapping track untouched; zero-duration notes ignored; percussion overlap never separated; and register it in tests/core/CMakeLists.txt as core.r6_theory_cadence_sep1 (PASS_REGULAR_EXPRESSION "r6_theory_cadence_sep1_check: OK", TIMEOUT 300)
- [x] T009 [US2] Add to the same file the bass/top cases on separated outer voices: a resting lowest line gives bass none (handled as MG-753 handles a resting lowest voice); the top is the highest line's last onset in the final span; the R28 tolerance applies unchanged
- [x] T010 [US2] Add the VoiceSeparation option {None (default), Sep1} to CadenceOptions and a public sep/1 helper declaration in include/midigenesis/theory/checkers_harmony.h (reuse MG-877's helper if it landed and passes T008; a differing rule is reported to the lead, never adopted)
- [x] T011 [US2] Implement the sep/1 line assignment (FR-003: rank by pitch among the track's positive-duration notes sounding at the note's onset, onset <= t < end; equal pitches by note-list order; no parameter or reading is tuned on observed results, FR-016) and the monophonic-line rule (FR-004: each note ends at min(own end, next onset in the line)) in src/theory/checkers_harmony.cpp
- [x] T012 [US2] Build the separated voice set in src/theory/checkers_harmony.cpp: order computed as MG-753 (declared, or mean pitch on unseparated tracks), each separated track replaced in place by lines 1..K named `<track name>.<k>`; every reading of both modes (labeller spans, bass with R28, top, section 11 table, chord-map bass/top, not-applicable reasons) runs on it; the quantisation guard keeps reading the input notes (FR-009)

## Phase 4: User Story 1 — chord-track songs return to scope (P1)

**Goal**: scope and report fields. **Independent test**: fixture and R6-004 default-mode census in core.r6_theory_cadence_sep1.

- [x] T013 [US1] Add to tests/r6/theory/cadence/cadence_sep1_check.cpp: a fixture with a monophonic melody, a monophonic bass and a chord track overlapping by 120 ticks at PPQ 480 (scope `monophonic_tracks`, no `diagnostic_polyphonic` flag, `polyphonic_tracks` [], `separated_tracks` [chord track], `voice_separation` "sep/1", line names in `voices`); a cadence whose highest voice is a line (evidence `separation` "sep/1" and `composition_tracks` [highest source, lowest source])
- [x] T014 [US1] Add the R6-004 default-mode census to the same file (tests/fixtures/r6/main/songs, default engine mode, no humanising, seed 20261203 as core.r6_seam_metrics loads them; sep/1 + quantisation guard V2): 0 songs `diagnostic_polyphonic`; songs 01, 02, 19, 21 (KEYS), 04, 05, 06 (GUITAR), 07, 09 (PIANO), 13, 14, 15 (PAD), 17, 18 (CHORDS) list that track in `separated_tracks`; print the per-song scope and separated tracks. Never run this on boundary-aware output
- [x] T015 [US1] Implement the report fields in src/theory/checkers_harmony.cpp and the JSON writer: with Sep1 only, `voice_separation` "sep/1", `separated_tracks` ascending, `polyphonic_tracks` [], no `diagnostic_polyphonic` flag, scope `declared_voices` | `monophonic_tracks` | `diagnostic_unquantised` (guard precedence unchanged); finding evidence `separation` "sep/1" and `composition_tracks` only when the highest or lowest voice is a line (FR-007, FR-008)

## Phase 5: User Story 3 — version 1 and monophonic results do not move (P1)

**Independent test**: byte comparisons in core.r6_theory_cadence_sep1 plus the unchanged MG-753 suites.

- [x] T016 [US3] Add to tests/r6/theory/cadence/cadence_sep1_check.cpp: default options give report bytes equal to explicit None with no new field (every dev fixture and the 24 R6-004 songs); with Sep1, every MG-753 dev cadence fixture and each R6-004 song with no overlapping voice track has findings and not-applicable entries byte-identical to the default run, and the report differs only by `voice_separation` and an empty `separated_tracks` (FR-002, FR-010)
- [x] T017 [US3] Run `ctest --preset agent-ninja-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller|core\.r6_theory_cadence_sep1)$"`: the MG-753 trio passes unchanged

## Phase 6: User Story 4 — seam reports use sep/1 under deviation 3 (P1)

- [x] T018 [US4] In tests/r6/seams/seam_metrics_check.cpp require `cadence_voice_separation` "sep/1" in every seam report and keep the worked example values; print the new fixture report sha256
- [x] T019 [US4] In src/analysis/metric_seam.cpp select Sep1 beside the MG-885 V2 guard and write `cadence_voice_separation` "sep/1" in the seam report (additive; `cadence_theory` stays "v1")
- [x] T020 [US4] Final deviation commit: add `code` (sha256, CR removed, of the nine files of the measure) and `fixture_reports_sha256` (from T018) to deviation 3 in docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json; no other field of the entry changes
- [x] T021 [US4] Note the sep/1 option in docs/lab/engineering/rounds/round6/contracts/cadence-checker.md (M10 paragraph: "MG-890 adds the declared sep/1 option; with it no report is diagnostic_polyphonic"); this file is not hashed by the seam freeze

## Phase 7: Polish and verification

- [x] T022 Run `ctest --preset agent-ninja-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_cadence_sep1|core\.r6_seam_metrics|governance\.r6_seam_contract_frozen)$"` (ledger acceptance tests) and confirm the held-out guard still passes with no new allow-list line
- [x] T023 `git merge main`, commit the merge at once, then the full Release suite through the build token (`ctest --preset agent-ninja-release -j 8 --timeout 900`); report per test
- [x] T024 Confirm in the branch history that the T005 commit precedes every commit touching a code file of the measure (`git log --format=%H -- <nine files>`), and report it with the T005 sha to the lead (SC-005)

## Dependencies

- T001 blocks everything. T002 blocks T005 when it applies. T003 -> T004 -> T005 -> T006 -> T007.
- US2 (T008-T012) before US1 (T013-T015), since the scope uses the separated voice set; US3 (T016-T017) after T015;
  US4 (T018-T021) after T017; T020 last among code changes; Polish after US4.
- External: MG-885 recorded (deviation 2); MG-877 optional (shared helper); MG-769 freeze waits on MG-890.
- Owner declines deviation 3 (FR-021): no task runs; the lead records MG-890 blocked with the owner's words and E17
  uses the 10-song fallback.
- Qt-free core (FR-020): guarded by the configure-time mg_core link check and governance.qt_free_core in the T023 suite.

## Parallel opportunities

- None inside the test file (T008, T009, T013, T014 and T016 edit the same file; serialise them).
- T021 (doc note) beside T018-T019.
- Everything else is sequential by design (deviation ordering).

## Implementation strategy

One slot, one branch. MVP = US2 + US1 (the separation and the scope); US3 and US4 complete the acceptance. No partial
merge: the branch merges only with deviation 3 complete (T020) and the full suite green.

## Phase 8: Convergence

- [x] T025 Make the voice-leading checker (MG-877 `separateSep1`) reuse the cadence checker's `sep1Lines` so one shared helper assigns lines per FR-020 (partial). Done: `separateSep1` now calls `sep1Lines`
- [x] T026 Name each line by its pitch rank, gaps kept, in both checkers (`sep1Lines` reports the ranks), with a rank-gap case in core.r6_theory_cadence_sep1, per FR-003 / FR-005 (partial; positional names differed from V7 when a rank had no note)
- [x] T027 Refresh the deviation 3 code map for the two changed files (checkers_harmony.cpp, checkers_harmony.h) in a final code-map commit after T025-T026; fixture_reports_sha256 unchanged (f068eec6...), per FR-012 / T020 (partial)
