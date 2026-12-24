# Converge: MG-3986

Read on 2026-12-23 at the commit that adds this file. Judged by reading the code and the assertion. Gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason. T020 and
the outcomes box are open. PE = `tests/core_standalone/plan_edit_check.cpp`, BK = `tests/cli/studio/song/brief_key_check.cpp`, FT =
`tests/gui/test_ai_song_flow.cpp` (`editedKeyAndNameAreUsedOrRefused`), ET = `tests/gui/test_plan_editor_panel.cpp`
(`renamedSectionKeepsItsOrigin`), FL = `src/composer/ai_song_flow.cpp`, ED = `src/orchestration/plan_editing.cpp`.

| Item | Code | Test | Verdict |
|---|---|---|---|
| FR-001, FR-002 key in every known way, a note alone is major | ED:310 | PE:88 (24 texts) | met |
| FR-003 unreadable key refused, field, text, examples | ED:310, FL:235 | PE:107; FT (`H sharp-ish`: message, no event stored) | met |
| FR-004 empty field keeps the plan's key | FL:234 | PE:115 | met |
| FR-005 key of a brief file, before a plan is asked for | `src/cli/studio/studio_song.cpp:125` | BK (`H sharp-ish`, `E and dark`: refused, no song branch) | met |
| FR-006 a renamed section keeps its details, tracks follow | FL:169 | PE:203 to PE:222 | met |
| FR-007 origin kept through rename, move, save and open | ED:543, ED:591, `src/gui/plan_editor_panel.cpp:28` | ET; PE:185 | met |
| FR-008 result table | FL:150, FL:169 | PE:199 to PE:277, at least one case for each row; a third row beside the plan's own `Verse` and `VERSE`: PE:263 | met |
| FR-009 an allowed, unused name for a new row | FL:212, `src/gui/plan_editor_panel.cpp:473` | PE:279; ET | met |
| FR-010 unedited plans keep their bytes | FL:229 | PE:167 (every example plan against the function as it was) | met |
| FR-011 stored plans without a rename keep their bytes | ED:543 | PE:187 | met |
| FR-012 the reason when the approved plan can't be shown | `src/gui/ai_song_flow.cpp:541` | FT, after opening again | met |
| FR-013 guide and brief file say which key texts are read | `docs/guides/ai-composer.md:1391`, `docs/cli/README.md:3302` | none, text | met |
| FR-014 the report compares keys as read | `src/orchestration/plan_report.cpp:87` | PE:121 (9 pairs); BK (4 keys: "kept", with the person's text) | met |
| SC-001 | as FR-001 to FR-003 | PE:88, PE:107 | met |
| SC-002 | as FR-006, FR-008 | PE:199 | met |
| SC-003 | as FR-010 | PE:167 | met |
| SC-004 nothing stored after a refusal, no AI asked | FL:229 is called before the plan is adopted | FT (number of events is equal); BK | met |
| US1 AC1 to AC3 | as FR-001 | PE:88, FT (`F#m`) | met |
| US1 AC4 | as FR-003 | FT | met |
| US1 AC5 | as FR-004, FR-010 | PE:115, PE:167 | met |
| US2 AC1, AC2, AC4 | as FR-006 | PE:203 to PE:212 | met |
| US2 AC3 same bytes after opening again | as FR-007 | PE:192 (the stored form is read back equal) | met |
| US3 AC1 to AC5 | as FR-008 | PE:214, PE:218, PE:241, PE:224, PE:227 | met |
| US4 AC1, AC2 | as FR-005 | BK | met |
| US4 AC3 | as FR-005 | BK | met |
| US4 AC4 `D minor` keeps its bytes | FL:234 writes the same note and mode as before | PE:167 (function); BK reads note and mode only | met |
| Edge case: a brief file with two sections of one name | `src/cli/studio/studio_song.cpp:703` | BK (`same_names`), written after this check as T023 | met by reading |

Ledger: AC-1 = US1, AC-2 = US2, AC-3 = US3, AC-4 = FR-010 and FR-011, AC-5 = US4 and FR-014.

Outcome: one task appended (T023). Open besides it: the run (T019) and the planted faults (T020).
