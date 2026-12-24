# Converge draft (writer): MG-4190 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T019: the T001 baseline on the pre-merge commit). By reading, the code of T002-T005, T008, T016
(checkers.h:141-149 CountedPlace; checkers_voice.cpp:1044 `counted` only when non-empty; metric_voice_findings.cpp:31,
:49, :111-124 crossed parts, :194-230 repeated leading tone), T011 (voice_consistency_check.cpp:7, :81) and T014
(studio_theory.cpp:305-307 rule selection; docs/cli/README.md:4035) is in the tree; boxes stay open until a build and
test log shows them (T015). The voice rate values do not change: (findings + counted) / observations equals the
version-1 raw value (core.r6_theory_voice_consistency), so no frozen metric value moves (lock r2).

Entry point: `studio theory check --input SONG --rules voice.parallel_fifths,voice.leading_tone --json` (midigenesis_ws
-> studio_theory.cpp -> metric_voice_findings.cpp). Input: a song where two parts cross (parallel by pitch, not by part)
or where the leading tone repeats then resolves. Visible result: no finding at that place; the metric family lists the
place under `counted` with mark crossed_parts / repeated_then_resolved / repeated. Stored: nothing (read).

| Item | Test (registered, no history/full label) | Plant (outside the repository; `git apply --check` clean) |
|---|---|---|
| AC-1 crossed parts | backlog.mg_4190.ac01_theory_check, backlog.mg_4190.ac01_held_note | planted-4190-cross.patch, planted-4190-held.patch |
| AC-2 repeated leading tone | backlog.mg_4190.ac02_theory_check | planted-4190-repeat.patch |
| AC-3 real faults still found | backlog.mg_4190.ac03_octave_through_crossing, ac03_unresolved_leading_tone | planted-4190-drop.patch |
| rates unchanged | core.r6_theory_voice_consistency | |
| readers' goldens | T001 tests before/after (T013, T019) | |
