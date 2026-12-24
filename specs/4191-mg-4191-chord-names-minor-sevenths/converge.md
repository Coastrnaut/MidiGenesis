# Converge draft (writer): MG-4191 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T013: the before-run of T001 can only be taken on the commit before the merge). By reading,
the code of T002-T004, the tests of T006 and T009 and the page of T010 are in the tree; their boxes stay open until a
build and test log shows them (T011). Plants (outside the repository, each `git apply --check` clean on this commit):
planted-4191-table.patch, planted-4191-tie.patch, planted-4191-vocab.patch.

Entry point: `studio theory check --input SONG --rules cad.type --json` (midigenesis_ws; studio_theory.cpp ->
checkers_harmony.cpp labelSpan :599, chord-map cadence :859-873, realised cadence :1042, romanForWide :71).
Input: a C major song ending G7 -> Am7 (vi7), G7 -> Cmaj7 (I7), Fmaj7 -> C (IV7). Visible result: a not_applicable
`unknown_chord` entry whose detail names vi7 / I7 / IV7 / i7; V7 -> I keeps its PAC finding. Stored: nothing (read).

| Item | Test (registered; no history/full label) |
|---|---|
| US1 AC (names on the person's way) | backlog.mg_4191.ac01_theory_check (in-process `studio theory check`, tests/cli/CMakeLists.txt:3082) |
| AC-1 labeller names the four | backlog.mg_4191.ac01 (core, tests/core/CMakeLists.txt:486-493); plant table |
| AC-2 present names unchanged, tie-break | backlog.mg_4191.ac02; plants tie, vocab |
| AC-3 cadences kept | backlog.mg_4191.ac03; plant vocab |
| Readers unchanged | T001 regex before/after (T012, T013) |
| Page | docs/cli/README.md:4035 names vi7, I7, IV7, i7 |
