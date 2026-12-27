# Outside converge: MG-2501 (piano roll edits announced to the screen reader)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (10)
The feature is not built: committed roll edits and the roll's scoped undo raise no announcement, there is no RollEdit kind or `editCommitted` signal, and the named test backlog.r8_228.ac01 is not registered. Only the refusal half exists, from MG-2522, and only for the studio window's roll.
| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | None. LayeredRollEditor (src/gui/pianoroll_edit.cpp) has no `editCommitted` signal; no code posts a committed edit to AlertCenter (src/gui/accessible_alerts.h:28 kinds Save..Edit, no RollEdit). | None (backlog.r8_228.ac01 not registered) | Undo label text only in the undo stack; not announced, not checked | yes |
| FR-002 | Partial. Studio window roll: MainWindow ctor src/gui/mainwindow.cpp:923-930 connects LayeredRollWidget::editRefused (src/gui/pianoroll_raster.h:333) to AlertCenter::post(Edit, Assertive) (src/gui/accessible_alerts.cpp:42). Extra roll window src/gui/aux_window.cpp:41-55 has no such connection. The text is rollRefusalAnnouncement (message + "Selected" + next step), not the bare status text the spec names. | backlog.r8_249.ac02 (tier_gate, Passed) for the main roll only (MG-2522; tests/gui/test_composer_accessibility_ext.cpp:299-341, assertion :319). No test for the aux roll or for all five refusal sources. | "Unlock the track in Track controls, or choose another track with Alt+Down." checked at test_composer_accessibility_ext.cpp:338 | yes (aux roll, all sources) |
| FR-003 | Partial. AlertCenter clears the repeat guard for Edit (accessible_alerts.cpp:44), shows status text (:49), never moves focus; but no committed-edit alert exists. | None for committed edits | None | yes |
| FR-004 | None. Scoped undo handler src/gui/pianoroll_edit.cpp:41-50 only calls view_->showStatus; its success text is not announced. (Its refusal goes through showRefusal -> editRefused, so it is announced in the main roll.) | None | "No active track to undo in." (pianoroll_edit.cpp:46); not announced, not checked | yes |
| FR-005 | Not applicable until FR-001 exists; nothing to compare. | None | None | yes |
| FR-006 | None. backlog.r8_228.ac01 is not in tests/qt/CMakeLists.txt nor in ctest-fc64-names.tsv. | None | None | yes |
| FR-007 | Met trivially (no new test; existing roll tests reach no provider). | test_layered_roll_gate (tier_gate, Passed) has no provider path | None | no |
| SC-001 | None (no committed-edit announcement). | None | None | yes |
| SC-002 | Partial: assertive refusal on a locked track in the main roll exists (mainwindow.cpp:923-930). | backlog.r8_249.ac02 (tier_gate, Passed) checks the refusal, not the "0 without a client" half for this feature | None | yes |
| SC-003 | None (no announcement path to compare). | None | None | yes |
| User story 1 / scenarios 1,3,5 | None | None | None | covered by FR-001/FR-003 rows |
## Gaps
- FR-001: committed roll edits are not announced at all.
- FR-002: the extra roll window's refusals are not announced; text differs from the status line text; not every refusal source is tested.
- FR-003: no repeat-free announcement of committed edits.
- FR-004: scoped undo results are not announced.
- FR-005: no proof that song bytes and revision are unchanged, both song kinds.
- FR-006: backlog.r8_228.ac01 not registered; no planted-fault run.
- SC-001: no test of 5 edit kinds.
- SC-002: no "0 announcements without a client" check for this feature.
- SC-003: no byte and revision comparison.
- Test: none of the feature's own tests exist in the gate.
