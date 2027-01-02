# Outside converge: MG-4191 (the chord checker names vi7, I7, IV7 and i7)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (3)
The naming, the not-applicable detail, the kept tie-break and the unchanged cadence vocabulary are built, reached from `midigenesis_ws studio theory check`, and proved by four passed gate tests, with every reader test of the plan passing. Missing: no recorded run of the three planted-fault patches, and no before-and-after list of the changed outputs that SC-003 asks for.

Entry point: `midigenesis_ws studio theory check --input SONG --rules cad.type --json`: command row src/cli/studio/studio_theory.cpp:843-844 -> cmdTheoryCheck :199 -> theory::checkCadences :310 -> src/theory/checkers_harmony.cpp:1085 checkCadences -> chordMapOn :798 and realisedOn :959 -> JSON :1158 (`detail` written only when not empty). Played-notes labels come from labelSpan (:722-760).

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 the labeller names vi7, I7, IV7, i7 in all 12 keys, status labelled | theory check -> checkCadences -> realisedOn -> labelSpan checkers_harmony.cpp:751 romanForWide (:71-81) | backlog.mg_4191.ac01_named (tier_gate, Passed): tests/r6/theory/cadence/mg4191_seventh_names_check.cpp:142-144, 48 cases :151 | none | none |
| FR-002 a chord-symbol chord-map span is named by the same table | chordMapOn -> declaredRoman checkers_harmony.cpp:599 romanForWide | ac01_named (Passed): :147-148 chord-map detail per key | none | none |
| FR-003 not-applicable unknown_chord carries the name alone (penultimate first), else empty | chord map checkers_harmony.cpp:870-874 outsideName (:90-94); played notes :1037-1043; JSON :1158 | ac01_named :148, :154 (written vi7), :156 (bVII empty); ac03_cadences_kept :223-225 both readings; backlog.mg_4191.ac01_theory_check (tier_gate, Passed): tests/cli/ws_provider/test_mg4191_cadence_names_cli.cpp:110-111, no entry on C :117 | CLI JSON `"reason": "unknown_chord", "detail": "vi7"`, checked by ac01_theory_check :110-111; docs/cli/README.md:4025 "names the chord in its detail", not checked by a test | none |
| FR-004 cadence vocabulary as frozen; judged cadences unchanged | inVocabulary checkers_harmony.cpp:83-87 unchanged, used at :869 and :1037 | backlog.mg_4191.ac03_cadences_kept (tier_gate, Passed): :223-225 never judged, :229-230 PAC kept; core.r6_theory_cadence_checker, core.r6_theory_cadence_modes, core.r6_theory_cadence_sep1 (Passed) | none | none |
| FR-005 tie-break uses only today's names | labelSpan checkers_harmony.cpp:730 romanFor (present table) | backlog.mg_4191.ac02_names_kept (tier_gate, Passed): :205 D F A C E over F stays ii7, same root, quality, pitch classes | none | none |
| FR-006 every name given today unchanged in every key | romanForWide returns romanFor first :72-73 | ac02_names_kept (Passed): :178 every present entry in 12 keys; core.r6_theory_chord_labeller (Passed) | none | none |
| FR-007 the plan lists every reader before code, each with what changes | doc: plan.md "Readers and stored readings (FR-007)" | the readers' tests all passed: core.r6_theory_chord_labeller, core.r6_cadence_realised, core.r6_seam_metrics, core.r6_mt_analyzers, core.r6_theory_v2_checkers, cli.r6_theory_check, cli.r6_seam_metrics_in_analyze, album.cadence_across_key_change (all tier_gate, Passed) | none | none |
| FR-008 a planted fault patch per criterion (table, tie, vocab) | patches kept outside the product (named in tests/r6/theory/cadence/mg4191_seventh_names_check.cpp:13-14) | the gate runs the clean code only; no planted run is recorded (T011 open) | none | no recorded planted run |
| SC-001 48 of 48 named | as FR-001 | ac01_named (Passed) :151 | none | none |
| SC-002 every chord named today keeps its name in 12 keys | as FR-006 | ac02_names_kept (Passed) :178 | none | none |
| SC-003 seam, section cadence and theory check tests unchanged; changed outputs listed with song and place | as FR-007 | core.r6_seam_metrics, album.cadence_across_key_change, cli.r6_theory_check, core.r6_theory_cadence_* (Passed) | none | no before-and-after list of changed outputs (T001, T012 open) |
| SC-004 each planted fault makes a test fail | as FR-008 | none recorded | none | no recorded planted run |

## Gaps
- FR-008 / SC-004: the three planted-fault patches have no recorded run showing a test fails (T013).
- SC-003: the before-and-after list of changed outputs (song, tick, new detail) is not written (T014).

## Changed outputs (T014, SC-003), 2027-01-01

Changed outputs, from the committed expectations before (1b9fc760c9) and after (c4f3744e99):

- main-01, realised_notes only: detail IV7 at ticks 37440 and 68160; spans from unknown to vi7 at 27360, 35040, 58080 and
  65760, to IV7 at 29280, 36960, 60000 and 67680.
- main-03, main-06 and the other expectation files of the plan's table: no change.

This replaces the runs of T001, T012 and T015. Compared once more on 2027-01-01, field by field, between 1b9fc760c9 and
main 89f1c1d619: tests/r6/theory/cli/goldens/main-01.check.json has these 2 details and 8 spans as its only differences,
and no other file of that folder changed.
