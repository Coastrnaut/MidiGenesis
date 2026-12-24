# Outside converge: MG-3940

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window Run controls tab, session controls bar Resume button -> SessionControlsBar::resume
(src/gui/session_controls_bar.cpp:179-197) with the items source wired by the studio (src/gui/studio_shell.cpp:1449-1451,
`s.sessions.load(sid)` -> resumableItems) -> ResumeChoiceDialog (src/gui/resume_choice.cpp) :190 -> Resume runs only
`controls_.resume` :197; Not now :193.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 choice before anything resumes | chain above | test_resume_choice (tier_gate) Passed, incl. studioWindowResumeShowsTheChoice (real studio window, tests/gui/test_resume_choice.cpp:236) | title "Resume this run?" checked |
| FR-002 resumable states | resumableItems (resume_choice.cpp) | test_resume_choice Passed | - |
| FR-003 one thumbnail per item, task order | ResumeChoiceDialog | test_resume_choice Passed (2 resumable + 1 finished; window slot) | names and states checked |
| FR-004 state marks | drawThumbnail / markFor | test_resume_choice Passed | mark texts checked |
| FR-005 size class from the screen | default screen source in the bar (screenAt window centre); sizeClassFor/thumbnailSize | test_resume_choice Passed (800/1366/2560/none) | size line checked |
| FR-006 legend = drawn marks | dialog legend | test_resume_choice Passed | entries checked |
| FR-007 Resume runs existing resume only | session_controls_bar.cpp:197 | test_resume_choice Passed (no runs-started growth, uncertain stays uncertain) | "Resumed from the saved records." |
| FR-008 Not now changes nothing | :193 | test_resume_choice Passed (also in the window slot) | "Nothing was resumed." checked |
| FR-009 accessible names, default button | dialog | test_resume_choice Passed (:219) | - |
| FR-010 offscreen planted sessions | test-only by design | test_resume_choice, test_session_controls_bar, test_context_ai_actions (tier_gate) Passed | - |
| SC-001..SC-005 | as above | test_resume_choice Passed (SC-005: 50 tasks < 200 ms, :228) | - |

Money/egress: Resume never starts, resends or retries a provider call itself (only the saved-records resume);
asserted by runs-started counts. Earlier Phase 8 Convergence task T018 (window proof) is present and passing. No gap.
