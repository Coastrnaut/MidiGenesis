# Converge (first look, the group 4 builder): MG-2715

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: no gap found at this look (FR-011's repeated fresh revision is not provoked by a case: research R179 'can't tell'). The converge that counts is the outside reader's (group brief 5b).

Entry point (ENTRY): `midigenesis_ws studio auto run --stop JSON --budget JSON` src/cli/studio/studio_auto.cpp:356 stopFrom
(:215-239: fixed_point, revision_cap, fresh_samples; validateStopRules src/orchestration/autonomy/autonomy_stop.cpp:40-42) ->
:480 `S.loop->run` -> AutonomyLoop::run src/orchestration/autonomy/autonomy_loop.cpp (evaluated revisions :799-800, :1028;
RuleStopPolicy::stop autonomy_stop.cpp:66-67; fresh phase :839ff; anytime phase :445, :612; fresh_outcome :517). The album
loop takes the same stop object (studio_auto.cpp:970). T = tests/r6/autonomy/stop/auto_fixed_point_check.cpp (registered
tests/core/CMakeLists.txt:1402-1410); E = tests/cli/group4/auto_fresh_end_to_end.cmake (cli.group4.auto_fresh_end_to_end,
tests/cli/CMakeLists.txt, the group's end-to-end through the binary).

| Item | (a) Caller from ENTRY | (b) Gate test (result, log) | Gap |
|---|---|---|---|
| FR-001 fixed_point | ENTRY -> autonomy_loop.cpp:1028 -> autonomy_stop.cpp:66 | backlog.r8_442.ac01 (T:106-146) pass | none |
| FR-002 revision_cap 1..64, <= max_iterations | ENTRY -> autonomy_stop.cpp:40 (refusal), :67 (stop) | backlog.r8_442.ac01 (T:136-145 refusals), ac02 (T:150-160); E (revision_cap 0 refused, exit 2, no run stored) | none |
| FR-003 fresh-samples phase | ENTRY -> autonomy_loop.cpp:839ff | backlog.r8_442.ac02 (T:162-202, cancel T:185-202); E (outcome revision_cap+budget_evaluations, 4 evaluations) | none |
| FR-004 best kept | autonomy_loop.cpp fresh phase select step | backlog.r8_442.ac02 (T:204-250) | none |
| FR-011 every song one evaluation | autonomy_loop.cpp fresh phase | backlog.r8_442.ac02 (T:173 evaluations 7); E (4 evaluations) | none |
| FR-005 anytime records phase/seed | autonomy_loop.cpp:445, :612 | backlog.r8_442.ac02 (T:176-181), ac03 (T:294); E (stored log holds fresh steps) | none |
| FR-006 outcome names both ends | autonomy_loop.cpp:517; output schema studio_auto.cpp:1104 | backlog.r8_442.ac03 (T:256-300); E (outcome check and its planted outcome) | none |
| FR-007 defaults unchanged | stop rules off by default (autonomy_stop.h:32) | backlog.r8_442.ac03 (T:302-334, every mock script replays); core.r6_auto_stop_rules, core.r6_auto_anytime_curve pass | none |
| FR-008 offline, mocks only | mock provider of the tests | T: providerRequests 0 (T:182); E: provider requests equal to the run without fresh samples | none |
| FR-009 tests ac01..ac03 | - | backlog.r8_442.ac01..ac03 pass | none |
| FR-010 no CHART or metric change | no metric file in the diff | - | none |
| SC-001..SC-004 | as FR-001, FR-003, FR-004, FR-007 | as above | none |
| KILL (brief 3b) | ENTRY killed at six points; at least one kill must come after the run was stored (d3281ab8ab, research R179) | E: every stored run intact and finished or named unfinished, run 1's log unchanged, the next run gives the reference answer, every stored log unchanged after the restart: pass (test-r179-2.log: 2 kills, 6 runs stored, 1 unfinished and named); plant planted-2715-kill-unfinished-unnamed.patch red (C01-red.log) | none |

Plants (C:/GIT/MidiGenesis-tmp/spec-handover/planted-2715-*.patch, red logs in 2715-plants-run-2026-12-24/): cap-ignored B01, default-phase B02b, fixed-point-never B03, fresh-ignores-cancel B04, fresh-skipped B05, last-kept B06, outcome-end-only B07b, fresh-seconds-ignored B21 (T014), kill-unfinished-unnamed C01: all red.
