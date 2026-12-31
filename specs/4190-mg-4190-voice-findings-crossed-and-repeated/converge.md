# Outside converge: MG-4190

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (1)

Entry point E: `midigenesis_ws studio theory check --input SONG --rules ... [--json]`: src/cli_ws/ws_cli.cpp:2752 `studio::run`
-> src/cli/studio/studio_theory.cpp:842-844 (`theory check` row) -> `cmdTheoryCheck` :199 -> :286 `checkVoiceLeadingMetric`
-> src/analysis/metric_voice_findings.cpp:79 (parallels :91-128, `crossedNotParallel` :49-60 called at :121; leading tones
:209-235) -> rule selection of findings and counted places studio_theory.cpp:287-292 -> `reportToJson`
src/theory/checkers_voice.cpp:1037-1056 (`counted` only when non-empty).
Other readers of the findings (FR-006, no own change): merge `voiceFindings` src/workspace/merge_conflicts.cpp:373-375;
`leadingToneUse` src/analysis/voice_details.cpp:117-119 (reached by `theory check --details`).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | E -> metric_voice_findings.cpp:85-89 addCounted keeps every v1 place; observations unchanged | backlog.mg_4190.ac04_values_kept; core.r6_theory_voice_consistency (voice_consistency_check.cpp:81-86 findings+counted); tier_gate; Passed | n/a | no |
| FR-002 | E -> :121-125 -> crossedNotParallel :49-60 (held part :57) | backlog.mg_4190.ac01_crossed_parts, .ac01_theory_check, .ac01_held_note; tier_gate; Passed | mark `crossed_parts`, witness `crossed: true`, both tracks; yes | no |
| FR-003 | E -> crossedNotParallel :55 returns false when parts cannot be told apart | backlog.mg_4190.ac03_true_parallels ((d) one track, mg4190_findings_check.cpp:134-135); tier_gate; Passed | n/a | no |
| FR-004 | E -> :221-231 (run to first other pitch; +1 -> repeated_then_resolved else repeated) | backlog.mg_4190.ac02_repeated_leading_tone, .ac02_theory_check, .ac03_unresolved_leading_tone (finding at tick 960); tier_gate; Passed | marks `repeated_then_resolved`, `repeated`; yes | no |
| FR-005 | E (unchanged branches :126-127) | backlog.mg_4190.ac03_true_parallels, .ac03_octave_through_crossing, .ac01_theory_check (true fifths, studio test :106-111); cli.r6_theory_check (goldens unchanged); tier_gate; Passed | n/a | no |
| FR-006 | E -> checkers_voice.cpp:1043-1052 `counted` beside `findings`; merge_conflicts.cpp:375 and voice_details.cpp:119 read `.findings` only | backlog.mg_4190.ac01_crossed_parts (JSON counted :110-114); core.r6_semantic_merge, core.voice_details; tier_gate; Passed | `counted` entries with schema `mg.theory.metric_counted/1`; yes | no |
| FR-010 | E text form prints the result document | backlog.mg_4190.ac01_theory_check (test_mg4190_theory_check_cli.cpp:101-104 text has `"counted"` and `crossed_parts`); tier_gate; Passed | yes | no |
| FR-007 | E -> checkers_voice.cpp:1043 (no key when empty) | backlog.mg_4190.ac04_values_kept (no key); .ac01_theory_check (:111 `counted` null); tier_gate; Passed | n/a | no |
| FR-008 | n/a (doc/process only): plan.md:42-52 readers table | n/a | n/a | no |
| FR-009 | tests on the person's way exist (theory check through midigenesis_ws, 5 cases); planted runs of 2026-12-24 red | the backlog.mg_4190.* studio tests; tier_gate; Passed | n/a | see SC-005 |
| SC-001 | E (as FR-002) | backlog.mg_4190.ac01_crossed_parts, .ac01_held_note; tier_gate; Passed | yes | no |
| SC-002 | E (as FR-004) | backlog.mg_4190.ac02_*, .ac03_unresolved_leading_tone; tier_gate; Passed | yes | no |
| SC-003 | E (as FR-001) | core.r6_theory_voice_consistency, backlog.mg_4190.ac04_values_kept; tier_gate; Passed | n/a | no |
| SC-004 | E (as FR-005) | backlog.mg_4190.ac03_*, cli.r6_theory_check; tier_gate; Passed | n/a | no |
| SC-005 | planted builds: the assertions would fail on the old reading (e.g. ac01 expects 0 where today gives 1), and all four plants ran red on 2026-12-24 | C:/GIT/MidiGenesis-tmp/spec-handover/g6-plants-run-2026-12-24 (cross round 1, held 3, repeat 4, drop 9) | n/a | no |

## Gaps

1. SC-005 / FR-009 / US1 AC4 / US2 AC4: no planted-fault run is recorded and the named patches are not in the tree
   (tasks.md T019).

## Correction (2026-12-30)

From C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md (sha256 96d7854de8), MG-4190 T015, read at cd0451833d, and checked
in C:/GIT/MidiGenesis-tmp/spec-handover/g6-plants-run-2026-12-24/SUMMARY.txt: rows FR-009 and SC-005 and gap 1 above are
out of date. The four planted runs are recorded and red there: 4190-cross (round 1), held (round 3), repeat (round 4) and
drop (round 9), each turning backlog.mg_4190.* red. The patches lie in spec-handover, not in the tree, as for every plant.
