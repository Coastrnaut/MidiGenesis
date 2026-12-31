# Tasks: Versioned cadence routes, two-mode audition and cadence closure (MG-2710)

**Input**: spec.md, plan.md, data-model.md, contracts/theory-check-cadence.md
**Feature CTest regex**: `^backlog\.r8_437\.` (ac01 = US1 CLI script, ac01_starts = the count of note starts,
ac01_subtypes = a played chorale, ac02 and ac02_order = US2
audition, ac03 = US3 closure and the key in effect); targeted with `^core\.r6_theory_cadence`, `^core\.r6_theory_chord_labeller$`,
`^core\.r6_theory_v2_checkers$`, `^core\.r6_seam_metrics$`, `^cli\.studio_theory_`, `^governance\.interface_index$`

**State 2026-12-31**: written anew on today's code with research's sentences (spec, sessions 2026-12-25 and 2026-12-26), from the
version of 2026-12-23 that was taken out of gate 2 (plan, "The 79 of gate 2"). Syntax checked only: not built, no test run and no
planted fault run. First build and run the same day: the checker gave what the spec says; three expectations of the tests were wrong and
are corrected (the unplayed original, the voice family, the half cadence example read in G). The second run: `write-grid` had left the
note ends off the grid, so the "quantised original" was itself unquantised and version 1 missed five of its six cadences; it now has its
ends on the grid too, and the test checks that. Every task stays open until a build, the runs and an outside reader.

**Planted faults** (each must turn a test red):
- PF-1: version 2 run with `CheckInput::Score` for a recorded song -> ac01: no `preprocessing`, `theory.preprocessing_missing` absent.
- PF-2: the default output gains a version field -> ac01, the golden of main-01.
- PF-3: two sources swapped in the order -> ac02_order.
- PF-4: HC mapped to `closed` -> ac03.
- PF-5: the chord-map key read from the song's first key -> ac02_order (a key change before the phrase end).
- PF-6: ends counted in `off_grid_notes_after_pre1` (the version of gate 2) -> ac01_starts, ac01.
- PF-7: `agree` false or true where a mode has no finding -> ac02_order.
- PF-8: `pre/1` applied to a plan -> ac01 (the plan read with and without it).

## Notes

- US2 scenario 3 says coverage is null when the realised mode has no finding, and an unreadable realised span gives none: ac02 (b)
  expects null coverage and the copied reason `unlabelled_span`.
- main-01 gives no realised cadence at all (its golden), so comparing its subtypes compared nothing with nothing. The performed copies
  come from main-06, which gives a PC, and `ac01_subtypes` plays a chorale with a PAC and an HC.
- An unknown option value is refused by the parameter schema with `studio.usage.params`, as an unknown `--style` is.
- The earlier ac03 compared the seam report before and after building the audition. That function only reads, so the comparison
  could not fail; the seam goldens (`core.r6_seam_metrics`) hold SC-003 instead.

## Phase 1: Setup

- [ ] T001 Register tests/r6/theory/cadence/mg2710_audition_check.cpp in tests/core/CMakeLists.txt after the MG-753 loop as `backlog.r8_437.ac01_starts`, `.ac01_subtypes`, `.ac02`, `.ac02_order` and `.ac03`, with rows in core-step-dropped-tests.tsv.
- [ ] T002 Register tests/r6/theory/cli/theory_mg2710_cli.cmake in tests/cli/CMakeLists.txt beside the MG-2700 loop (~line 1206) as `backlog.r8_437.ac01` with `-DWS=$<TARGET_FILE:midigenesis_ws>`, `-DRUNNER=$<TARGET_FILE:mg_core_tests>`,
  `-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl`, `-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2710`, the same PATH/QT_PLUGIN_PATH environment and TIMEOUT 300; add governance rows only if those checks ask.

## Phase 2: Foundational

- [ ] T003 [P] Declare `CadenceAuditionRow` and `auditionCadences(const CadenceResult&, const Composition&)` plus `toJson` in include/midigenesis/theory/cadence_audition.h (new, Qt-free); fields per data-model.md: "ambiguity_source (none | realised_unlabelled | realised_low_coverage | realised_unknown | key_differs | no_chord_map | not_applicable | classification)", "coverage {penultimate, final} (6 decimals | null)", "closure {realised, chord_map} (closed | open | none | null)".

## Phase 3: User Story 1 - versioned route (P1)

- [ ] T004 [US1] Write tests/r6/theory/cli/theory_mg2710_cli.cmake: first run `RUNNER mg2710_audition_check write-performed SONG WORK/performed.mid` (a mode of the ac02/ac03 program that compiles main-06.mgl, puts every pitched note on the grid (`write-grid` writes only that: the quantised original), moves each by +10, -15, +15 ticks in turn and writes SMF; `write-late` also puts one note 35 ticks after a beat; no committed binary); assert default output equals the plain `theory check` output byte for byte; version 1 scope `diagnostic_unquantised`; `--cadence-definitions 2 --preprocessing pre/1` gives `preprocessing` "pre/1", `off_grid_notes_after_pre1` 0, a scope other than `diagnostic_unquantised`, same subtypes as the quantised original read on version 1; the late copy stays `diagnostic_unquantised` and counts 1; `--audition` changes nothing but its own field; version 2 without `--preprocessing` gives cadence error `theory.preprocessing_missing` while the voice and metric families stay as in version 1; `--voice-separation sep/1` gives `voice_separation`; every new option together gives the same bytes twice (US1 scenario 6, SC-004); `--preprocessing` alone gives `studio.usage.cadence_options` (PF-1, PF-2).
- [ ] T005 [US1] Parse and check the options in src/cli/studio/studio_theory.cpp (after the rule selection, ~line 222) and run `theory::checkCadencesDefinitionsV2` with `CadenceV2Options{base (voiceSeparation), input from realisationOf (mgl_plan = Score, else Performed), preprocessing}` in the cadence block (~line 307); version 1 keeps `theory::checkCadences(c, base)`. Count note starts only in src/theory/checkers_cadence_v2.cpp.
- [ ] T006 [US1] Add the options to the params schema of `theory check` (~lines 729-742) and to docs/cli/README.md (theory check section).

## Phase 4: User Story 2 - two-mode audition (P1)

- [ ] T007 [US2] Write ac02 in tests/r6/theory/cadence/mg2710_audition_check.cpp (also holding the `write-performed` mode used by T004): planted three-phrase passage: (a) both PAC -> agree, `none`; (b) realised final span an open fifth over the chord map's I -> `realised_unlabelled`, coverage null; `ac02_order`: every source, the order and `agree` on reports written by hand; (c) the same notes without chord map -> `no_chord_map`; rows sorted by tick; `coverage_floor` equals the report's (PF-3).
- [ ] T008 [US2] Implement src/theory/cadence_audition.cpp: union of finding ticks and tick-level not-applicable entries of both reports; read coverage from `evidence.labels` of the realised finding and the cause from its not-applicable entry; ambiguity order as spec US2 scenario 2 (realised_unlabelled, realised_low_coverage, realised_unknown, key_differs, no_chord_map, not_applicable, classification) with the clarified status/reason mapping; key_differs compares the realised key with the declared key in effect at the phrase end.
- [ ] T009 [US2] Add `--audition` to studio_theory.cpp: `families.cadence.cadence_audition = toJson(auditionCadences(...))` for both versions (version 2 uses `CadenceV2Result::result`).

## Phase 5: User Story 3 - closure and modulating key lookup (P2)

- [ ] T010 [US3] Write ac03: a phrase ending on V in C major gives HC with `closure` open in both modes; a passage with a declared key change to G major before its second phrase end gives the chord-map finding PAC with evidence key G major (PF-4).
- [ ] T011 [US3] Add the closure map (PAC/IAC/PC closed, HC/DC open, none none, null when no finding) to cadence_audition.cpp.

## Phase 6: Polish

- [ ] T012 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the schema change; run the targeted tests through the test pool (quickstart.md); confirm every MG-753, MG-877, MG-890, seam and theory CLI golden unchanged and no registry row or metric value changed.

## Dependencies

T001/T002 -> T003. US1 (T004-T006) needs T002 and the `write-performed` mode of the T001 program. US2 (T007-T009) and US3 (T010-T011) need T001 and T003; T009 needs T005's option parsing. T012 last.

## Parallel examples

T003 beside T004; T007 beside T005.

## Implementation strategy

Split: MG-2710a = US1 (about 1.5 h); MG-2710b = US2 + US3 (about 1.5 h). Not planned, needs a research or owner ruling:
MG-756's HC count at a boundary, and the NA-0937 routing of three named metrics.
