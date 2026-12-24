# Outside converge: MG-2468 (guided mode: edit a candidate, automatic analysis, plan digest, mode matrix)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
The studio Approval inbox offers Edit candidate (Alt+I) and Discard edit (Alt+Y), stores the person's edit with `edited_from`, commits it on approval, and shows each guided candidate's offline analysis on refresh. Plan approval follows the plan digest, and the mode matrix is checked cell by cell. The four backlog.r8_195 tests and the core and studio tests all passed in the gate. Note: every tasks.md box is still unticked although the work is built. This reader ticks nothing.

Studio path used below ("inbox"): studio window Approval inbox tab src/gui/studio_shell.cpp:1303-1305 `new ApprovalInboxPanel` -> src/gui/approval_inbox_panel.cpp (buttons :81-105, shortcuts :128-134, slots :137-151).

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | inbox Edit candidate :96 / Alt+I :128 -> :142 `editSelected` :284 (modal dialog :298, roll :309) -> :327 `editSelectedWith` -> :335 `orch::storeEditedCandidate` src/orchestration/candidates/candidate_store.cpp:348; `edited_from` written :197 | backlog.r8_195.ac01, core.guided_edit (tier_gate, Passed): tests/core_standalone/guided_edit_check.cpp:138-146; gui.approval_inbox.edit_candidate (tier_gate, Passed): tests/gui/test_approval_inbox_panel.cpp:586-592 | "Edit candidate (Alt+I)", "Your edit is saved", "Edited by you from <role>'s candidate" (src/orchestration/approval_inbox.cpp:160); checked test_approval_inbox_panel.cpp:587, :590 | none |
| FR-002 | inbox -> storeEditedCandidate (validation, `checkLocksBeforeSaving`) candidate_store.cpp:348 onward | core.guided_edit (Passed): :128 (`cand.edit.lock`), :133-134 (`cand.edit.invalid`, nothing stored) | refusal shown in the panel status; not checked by a GUI test | none |
| FR-003 | inbox Approve :81/:137 -> `decide` :249 -> :262 `actions_->decide` -> src/orchestration/approval_inbox.cpp:370 `decideCandidate` src/orchestration/guided_mode.cpp:210 | backlog.r8_195.ac01 (Passed): guided_edit_check.cpp:166-172 (one new version equal to the edit); stale base :201-207 | "Approved"; checked test_approval_inbox_panel.cpp:613-614 | none |
| FR-004 | decideCandidate guided_mode.cpp:242 copies `editedFrom`; decision JSON :90 | backlog.r8_195.ac01 (Passed): :169 (candidate = edited hash, edited_from = original, actor "user"), :174 (original bytes unchanged), :176 | none | none |
| FR-005 | panel passes `TaskActor::user()` :335; core refuses others in storeEditedCandidate | core.guided_edit (Passed): :118 (`orch.guided.not_permitted`) | none | none |
| FR-006 | inbox `refresh` :154 -> :159 `orch::buildApprovalInbox` -> analysis line src/orchestration/approval_inbox.cpp:52-80, row text :162 | backlog.r8_195.ac02, gui.approval_inbox.auto_analysis (tier_gate, Passed): test_approval_inbox_panel.cpp:494-495, :500-504, :529 (collaborative row unchanged) | "Analysis: 1 added, 0 removed, 0 changed; tracks Bass; locks ok;", "Analysis not available: ..."; checked :494, :500 | none |
| FR-007 | as FR-006 (in-memory, no write) | backlog.r8_195.ac02 (Passed): :509 (no events stored), :510 (no provider attempts) | none | none |
| FR-008 | studio plan review src/orchestration/llm_song_plan.cpp:1532 `decidePlan`; inbox plan items approval_inbox.cpp:224 `planChoiceFor`; task start refused guided_mode.cpp:330-337 | backlog.r8_195.ac03 (tier_gate, Passed): tests/core_standalone/guided_mode_check.cpp:49 (same title, refused), :53-57 (re-approval, both digests), :59-62 (revise withdraws) | "the person has not approved this plan yet; no task may start" (code checked :49, :61; text not checked) | none |
| FR-009 | inbox ingestion/list/analysis/edit as above | backlog.r8_195.ac04 (tier_gate, Passed): guided_edit_check.cpp:245-252 (heads and main token unchanged); :145, :162; GUI :592, :601 | none | none |
| FR-010 | entry: CTest check of the table src/orchestration/mode_matrix.cpp:8 against the real mode controllers (guided_mode.cpp checkTransition, reached from the studio); policy version kept: approval_inbox.cpp:385 `effectiveFor` | core.mode_transition_matrix (tier_gate, Passed): tests/core_standalone/mode_matrix_check.cpp:72, :101 (0 mismatches), policyKept :111-133 | none | none |
| FR-011 | candidate_store.cpp:252-254 and guided_mode.cpp:122-124 read the member only when present | core.guided_edit (Passed): :216-219 (old record bytes and hash unchanged), :228-234 (old decision) | none | none |
| FR-012 | accessible names approval_inbox_panel.cpp:98, :101, :298, :309; shortcuts :128-134; focus back :323; words for states :178 (", your edit (superseded)"), analysis-unavailable text; keyboard rows tools/repo_check/data/ux/keyboard.md:156-157 | gui.approval_inbox.edit_candidate (Passed): :570-580 (Escape, focus returns to the list); gui.menu_letters_free (tier_gate, Passed) | "Edit candidate (Alt+I)", "Discard edit (Alt+Y)", dialog name "Edit candidate" checked :573 | none |
| FR-014 | no provider path in edit, analysis or matrix | core.guided_edit (Passed): :181-182 (no dispatch intent, no request-journal attempt); backlog.r8_195.ac02 :510 | none | none |
| FR-013 | test-only rule | all tests above use mock candidates (mgtest::produceCandidate) and no provider; core.guided_edit :141 provenance copied | none | none |
| SC-001 | as FR-001/FR-003 | backlog.r8_195.ac01 (Passed): :171-174 | none | none |
| SC-002 | as FR-006 | backlog.r8_195.ac02 (Passed): :494, :507, :510 | none | none |
| SC-003 | as FR-008 | backlog.r8_195.ac03 (Passed): :49, :61 | none | none |
| SC-004 | as FR-009 | backlog.r8_195.ac04 (Passed): :246, :248 | none | none |
| SC-005 | as FR-010 | core.mode_transition_matrix (Passed): :101 | none | none |
| SC-006 | planted faults PF-1..PF-6 hit the assertions named above (ac01 :169, ac02 :494, ac03 :49/:61, ac04 :246, matrix :101, guided_edit :216-217) | the same tests, all Passed | none | none |

## Gaps
None.
