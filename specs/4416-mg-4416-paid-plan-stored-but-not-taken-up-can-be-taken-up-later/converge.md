# Converge: MG-4416

**Out of date (2026-12-31).** Written on the old branch; its line numbers don't hold on today's main. Another reader makes a new one after the merge.

From reading, 2026-12-23. The code, the tests and each planted fault passed the compiler's syntax check only. Nothing is built or run, so every
task and checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, FR-002, SC-001, SC-003 | src/cli/studio/studio_song.cpp:372, 558, 661, 897 | tests/cli/studio/song/paid_answer_check.cpp:991, 1026 |
| FR-003, SC-004 | src/cli/studio/studio_song.cpp:380, 698 | tests/cli/studio/song/paid_answer_check.cpp:1197 |
| FR-004 | src/cli/studio/studio_song.cpp:684 | tests/cli/studio/song/paid_answer_check.cpp:1233 |
| FR-005, SC-002 | src/cli/studio/studio_song.cpp:553 | tests/cli/studio/song/paid_answer_check.cpp:1130 |
| FR-006 | src/cli/studio/studio_song.cpp:549; src/cli/studio/studio_core.cpp:1018 | tests/cli/studio/song/paid_answer_check.cpp:1136, 1140 |
| FR-007 | src/cli/studio/studio_song.cpp:677, 393 | tests/cli/studio/song/paid_answer_check.cpp:1161 |
| FR-008 | src/cli/studio/studio_core.cpp:538; src/cli/studio/studio_song.cpp:798 | tests/cli/studio/song/paid_answer_check.cpp:1041 |
| FR-009 | src/cli/studio/studio_song.cpp:1178 | tests/cli/studio/song/paid_answer_check.cpp:1046, 1205 |
| FR-010 | src/composer/ai_song_flow.cpp:122; src/gui/ai_song_flow.cpp:144 | tests/gui/test_ai_song_flow.cpp:659 |
| FR-011 | the request, its checks and its booking are not in the change | tests/cli/studio/song/paid_answer_check.cpp:548; core.mg4205.cut_reply |
| FR-012 | docs/cli/README.md:3673, 4432 | reading |

## Open

- The build, the tests and each planted fault once.
- The generated command catalog is older than the code on this branch; it is to be generated again after the merge and then shows the new option and `waiting_plan`.
- MG-4363 has not passed yet. When it is recorded, the sentence of its FR-010 on a stored plan and its "Known gap" need an amendment that names this feature.
