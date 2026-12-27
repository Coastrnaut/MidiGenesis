# Tasks: Versioned cadence routes, two-mode audition and cadence closure (MG-2710)

**Input**: spec.md, plan.md, data-model.md, contracts/theory-check-cadence.md
**Feature CTest regex**: `^backlog\.r8_437\.ac0[1-3]$` (ac01 = US1 CLI script, ac02 = US2 audition, ac03 = US3 closure and
modulating key lookup); targeted with `^core\.r6_theory_cadence`, `^core\.r6_theory_chord_labeller$`,
`^core\.r6_theory_v2_checkers$`, `^core\.r6_seam_metrics$`, `^cli\.studio_theory_`, `^governance\.interface_index$`
**Planted faults** (each must turn a test red):
- PF-1: version 2 run with `CheckInput::Score` for a recorded song -> ac01 sees `diagnostic_unquantised`, no `preprocessing`.
- PF-2: default output gains a version field -> ac01 byte-identity against the MG-2700 golden run fails.
- PF-3: ambiguity order swapped (key_differs before realised_unlabelled) -> ac02 case (b) fails.
- PF-4: HC mapped to `closed` -> ac03 fails.
- PF-5: chord-map key read from the song's first key -> ac03 modulating case gives none, not PAC.
- PF-6: MG-753 behaviour (no options, no audition) -> all three fail.

## Implementation notes (lead decisions, reversible, slot-4 2026-12-23; written, not yet built)

- T007 says case (b) has "coverage present", but US2 scenario 3 says coverage is null when the realised mode has no
  finding there, and an unlabelled realised span gives no realised finding (MG-753 records `unlabelled_span`). The spec
  wins: ac02 asserts null coverage in (b) and the copied reason `unlabelled_span`.
- T005 `checker_version` (studio_theory.cpp) belongs to `theory export-notes`, which takes no cadence option, so it is
  unchanged; version 2 is named by the cadence family's `definitions_version` and `definitions_sha256` (FR-002).
- An unknown option value (`--cadence-definitions 3`) is refused by the parameter schema with `studio.usage.params`
  (as an unknown `--style` is); `studio.usage.cadence_options` covers the combinations of the edge cases.

## Phase 1: Setup

- [ ] T001 Register tests/r6/theory/cadence/mg2710_audition_check.cpp in tests/core/CMakeLists.txt after the MG-753 loop (~line 358): `mg_test_program(mg_core_tests mg2710_audition_check ...)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.r8_437.ac02 ... ac02)` and `backlog.r8_437.ac03 ... ac03`, PASS_REGULAR_EXPRESSION "mg2710_audition_check: OK", TIMEOUT 300.
- [ ] T002 Register tests/r6/theory/cli/theory_mg2710_cli.cmake in tests/cli/CMakeLists.txt beside the MG-2700 loop (~line 1206) as `backlog.r8_437.ac01` with `-DWS=$<TARGET_FILE:midigenesis_ws>`, `-DRUNNER=$<TARGET_FILE:mg_core_tests>`,
  `-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl`, `-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2710`, the same PATH/QT_PLUGIN_PATH environment and TIMEOUT 300; add governance rows only if those checks ask.

## Phase 2: Foundational

- [ ] T003 [P] Declare `CadenceAuditionRow` and `auditionCadences(const CadenceResult&, const Composition&)` plus `toJson` in include/midigenesis/theory/cadence_audition.h (new, Qt-free); fields per data-model.md: "ambiguity_source (none | realised_unlabelled | realised_low_coverage | realised_unknown | key_differs | no_chord_map | not_applicable | classification)", "coverage {penultimate, final} (6 decimals | null)", "closure {realised, chord_map} (closed | open | none | null)".

## Phase 3: User Story 1 - versioned route (P1)

- [ ] T004 [US1] Write tests/r6/theory/cli/theory_mg2710_cli.cmake: first run `RUNNER mg2710_audition_check write-performed SONG WORK/performed.mid` (a mode of the ac02/ac03 program that compiles main-01.mgl, moves every pitched onset by a fixed planted pattern of +10, -15, +20 ticks and writes SMF; no committed binary); assert default output equals the plain `theory check` output byte for byte; version 1 scope `diagnostic_unquantised`; `--cadence-definitions 2 --preprocessing pre/1` gives `preprocessing` "pre/1", `off_grid_notes_after_pre1` 0, same subtypes as main-01.mgl; version 2 without `--preprocessing` gives cadence error `theory.preprocessing_missing` while the voice family still reports; `--voice-separation sep/1` gives `voice_separation`; `--preprocessing` alone gives `studio.usage.cadence_options` (PF-1, PF-2).
- [ ] T005 [US1] Parse and check the options in src/cli/studio/studio_theory.cpp (after the rule selection, ~line 222) and run `theory::checkCadencesDefinitionsV2` with `CadenceV2Options{base (voiceSeparation), input from realisationOf (mgl_plan = Score, else Performed), preprocessing}` in the cadence block (~line 307); version 1 keeps `theory::checkCadences(c, base)`; extend `checker_version` (line 696) only for version 2.
- [ ] T006 [US1] Add the options to the params schema of `theory check` (~lines 729-742) and to docs/cli/README.md (theory check section).

## Phase 4: User Story 2 - two-mode audition (P1)

- [ ] T007 [US2] Write ac02 in tests/r6/theory/cadence/mg2710_audition_check.cpp (also holding the `write-performed` mode used by T004): planted three-phrase passage: (a) both PAC -> agree, `none`; (b) realised final span an open fifth over the chord map's I -> `realised_unlabelled`, coverage present; (c) the same notes without chord map -> `no_chord_map`; rows sorted by tick; `coverage_floor` equals the report's (PF-3).
- [ ] T008 [US2] Implement src/theory/cadence_audition.cpp: union of finding ticks and tick-level not-applicable entries of both reports; read `evidence.labels.penultimate/final` (status, reason, coverage) from the realised finding; ambiguity order as spec US2 scenario 2 (realised_unlabelled, realised_low_coverage, realised_unknown, key_differs, no_chord_map, not_applicable, classification) with the clarified status/reason mapping; key_differs compares the realised key with the chord-map finding's key.
- [ ] T009 [US2] Add `--audition` to studio_theory.cpp: `families.cadence.cadence_audition = toJson(auditionCadences(...))` for both versions (version 2 uses `CadenceV2Result::result`).

## Phase 5: User Story 3 - closure and modulating key lookup (P2)

- [ ] T010 [US3] Write ac03: a phrase ending on V in C major gives HC with `closure` open in both modes and an unchanged `seam.cadence_at_boundary` value for the same song (read through the registry report before and after building the audition); a passage with a declared key change to G major before its second phrase end gives the chord-map finding PAC with evidence key G major (PF-4, PF-5).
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
