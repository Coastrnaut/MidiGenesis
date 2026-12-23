# MG-4263 resume note (2026-12-23 ~01:10 EST)

Branch fix/mg-4263-limited-merge from 2545c2dbc6. Done: specify, clarify, plan (+research, data-model, contract,
quickstart), checklist (checklists/merge.md, 27 open boxes; requirements.md open too), tasks (T001-T028, open), analyze
(analysis.md). Reader C's three points are in the spec (FR-001 kinds, FR-005 note, FR-014).

Next, in order:
1. Fold analysis C1 (task for FR-011), C2 (commit kind in plan D2) and U1 (D4 reach) into plan/tasks; commit.
2. A reader who did not write the spec judges checklists/requirements.md and checklists/merge.md.
3. After batch Q's gate: bind MG-4263 (T001), `git merge main`, then implement tests first (T002-T005), code (T006 on).
4. Build `midigenesis_ws mg_core_tests mg_studio_tests` through the token (SLOTS=5, -j 5) and run the tasks.md regex.
5. Report the merge.numbers finding: a merge that only adds merge.numbers detaches an attached plan today
   (plan_bridge.cpp:79 sameMusic compares the whole song text, document_bridge.cpp:57-66), and merge.numbers travels in
   exported .mgproj files (score.cpp:89).
