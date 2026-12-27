# Outside converge: MG-3986 (plan edit of the key or a section name is used in full or refused)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (3)
The key field, the brief file's key, the section renames and the result table are reached from the studio window (Plan editor, Approve plan) and from `studio song create --brief`, and their gate tests passed. Missing: a test for an empty or blank `key.value` in a brief file, and any test of the guide texts (FR-008 table, FR-013 key texts).

Paths: GUI = Approve button src/gui/ai_song_flow.cpp:784 -> AiSongFlowPanel::triggerPrimary :876/:880 -> AiSongFlow::approvePlan :424 -> composer::generationPlanText :476 -> src/composer/ai_song_flow.cpp:230. CLI = `studio song create` registered src/cli/studio/studio_song.cpp:1166 -> cmdSongCreate :369 -> readBriefFile :438 -> :100. PE = tests/core_standalone/plan_edit_check.cpp, BK = tests/cli/studio/song/brief_key_check.cpp, FT = tests/gui/test_ai_song_flow.cpp, ET = tests/gui/test_plan_editor_panel.cpp. Gate 2 results: ai.plan_edit_key, ai.plan_edit_section, ai.brief_key_text, test_ai_song_flow, test_plan_editor_panel, core.plan_editing: all tier_gate, all Passed.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | GUI -> generationPlanText :235-238 -> planKeyFromText src/orchestration/plan_editing.cpp:315 | ai.plan_edit_key (tier_gate, Passed), 23 texts PE:99, PE:104; FT `F#m` | none | None |
| FR-002 | same, noteAndMode in planKeyFromText :323 | ai.plan_edit_key (Passed), `E`, `e`, `Bb`, `in the key of E` -> major, PE:91-95 | guide "A note alone is a major key" ai-composer.md:1540-1541, unchecked | None |
| FR-003 | planKeyFromText :326, wrapped "the key field: " ai_song_flow.cpp:237; window "Not approved: %1" src/gui/ai_song_flow.cpp:478 | ai.plan_edit_key (Passed) PE:110; test_ai_song_flow (Passed) FT:405, nothing stored FT:407 | "the key field: "H sharp-ish" can't be read as a key; write it like F#m, F# minor or E", checked PE:110, FT:405 | None |
| FR-004 | generationPlanText :235 (empty keeps doc.key) | ai.plan_edit_key (Passed) PE:117 | guide "If you empty the field, the plan's key stays", unchecked | None |
| FR-005 | CLI -> readBriefFile studio_song.cpp:125-128 (planKeyFromText before plan or save) | ai.brief_key_text (tier_gate, Passed) BK:165-169 for `H sharp-ish`, `E and dark`; empty or blank `key.value` not tested | "key.value: ... can't be read as a key; write it like F#m, F# minor or E; nothing was saved", checked BK:166 | Empty/blank key.value untested |
| FR-006 | GUI -> generationPlanText -> applySections / track rename ai_song_flow.cpp:169-210 | ai.plan_edit_section (tier_gate, Passed) PE:207, PE:212, PE:222 | none | None |
| FR-007 | Plan editor tab src/gui/studio_shell.cpp:1229-1234 -> PlanEditorPanel draft src/gui/plan_editor_panel.cpp:264, setDraft :292-299; stored `from` plan_editing.cpp (read/write) | test_plan_editor_panel (tier_gate, Passed) renamedSectionKeepsItsOrigin ET:80-107 (rename, move, save, open); ai.plan_edit_section PE:194 | none | None |
| FR-008 | GUI -> sectionNameProblem ai_song_flow.cpp:151, refusal :174; matching :169-210 | ai.plan_edit_section (Passed): each table row PE:224-256, own Verse/VERSE PE:262-276 | refusal messages checked PE:241-251 (expectSections); guide table ai-composer.md:1545-1555 not checked by any test | Guide table unchecked |
| FR-009 | Plan editor add row PlanEditorPanel::addSection plan_editor_panel.cpp:466-476 -> composer::allowedSectionName | ai.plan_edit_section (Passed) PE:279-283; test_plan_editor_panel (Passed) ET:92-95 | none | None |
| FR-010 | generationPlanText ai_song_flow.cpp:230 | ai.plan_edit_section (Passed): every example plan against the old function PE:175-178 | none | None |
| FR-011 | planDraftToJson writes `from` only when renamed (plan_editing.cpp) via Plan editor save | ai.plan_edit_section (Passed) PE:188, PE:190 | none | None |
| FR-012 | window plan view src/gui/ai_song_flow.cpp:612 | test_ai_song_flow (Passed) FT:450 | "The approved plan can't be shown: %1", checked FT:450 | None |
| FR-013 | guide docs/guides/ai-composer.md:1539-1541; CLI doc docs/cli/README.md:3643 | none checks these texts | key texts in the guide and the brief-file description, unchecked | Doc text has no test |
| FR-014 | CLI -> plan report comparedKey src/orchestration/plan_report.cpp:87-95 | ai.plan_edit_key (Passed) 9 pairs PE:121-125; ai.brief_key_text (Passed) BK:159 ("kept", person's text) | report row "kept", checked BK:159 | None |
| SC-001 | as FR-001..FR-003 | ai.plan_edit_key (Passed) PE:99, PE:110 | as FR-003 | None |
| SC-002 | as FR-006, FR-008 | ai.plan_edit_section (Passed) PE:224-256 (one section's details to one row only PE:236) | none | None |
| SC-003 | as FR-010 | ai.plan_edit_section (Passed) PE:175-178 (at least 10 example plans) | none | None |
| SC-004 | GUI approvePlan checks the text :476 before adopting :494; CLI refuses in readBriefFile before any plan | test_ai_song_flow (Passed) FT:407 (event count unchanged); ai.brief_key_text (Passed) BK:169 (no song branch), built-in planner only BK:3 | "nothing was saved", checked BK:166 | None |

## Gaps
- FR-005: no test for an empty or blank `key.value` in a brief file.
- FR-008: the guide's result table is not checked by any test.
- FR-013: the guide and brief-file key texts are not checked by any test.
