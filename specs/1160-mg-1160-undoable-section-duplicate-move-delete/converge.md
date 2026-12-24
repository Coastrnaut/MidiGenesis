# Outside converge: MG-1160

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window Section editing panel (src/gui/studio_shell.cpp:984 creates SectionEditPanel), operation box
entry "Delete with its bars" (src/gui/section_edit_panel.cpp:41), Preview, then Commit (:74, :163) -> SectionEditPanel::commit
:300-313 -> StudioDocument::apply (one undo step) -> arrange::commitSectionEdit (src/arrange/section_edit.cpp).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 delete op, ownership by onset, locks | panel chain above -> section_edit.cpp plan/commit | core.section_edit (tier_gate) Passed | - |
| FR-002 bars + owned material removed | same | core.section_edit Passed | - |
| FR-003 one revision, one undo step | section_edit_panel.cpp:309 doc_->apply | workspace.section_ops_undo (tier_gate) Passed | "<label> (one undo step)." (:313) checked by test_section_edit_panel |
| FR-004 / FR-009 undo restores the hash at branch head | workspace service undo | workspace.section_ops_undo Passed (snapshot("main") compared, tests/core_standalone/section_ops_undo_check.cpp:29, :105) | - |
| FR-005 / FR-013 lock refusals | section_edit.cpp refusals | workspace.section_ops_undo Passed (:143-144 section.locked) ; core.section_edit Passed | "Not committed: <reason>" (:313) |
| FR-006 last section refused | section_edit.cpp | workspace.section_ops_undo Passed (:145) | - |
| FR-007 Delete offered in the panel | section_edit_panel.cpp:41, :224, :235 | test_section_edit_panel (tier_gate) Passed (selects "Delete with its bars", summary "Delete section 'verse'"); test_group3_studio_journey (tier_gate) Passed | checked |
| FR-008 test coverage list | test-only by design; stale revision ws.service.stale :188-193, chain undo/redo :112-125 | workspace.section_ops_undo Passed | - |
| FR-010 no keep-in-place policy | section_edit_panel.cpp:224 (Delete returns before the content policy), :235 | test_section_edit_panel Passed | - |
| FR-011 settings carried over the cut, notice | section_edit.cpp (T002/T009) | core.section_edit Passed (checkDeleteOrder) | notice checked in core.section_edit |
| FR-012 metre change refused naming the bar | section_edit.cpp section.meter_varies | core.section_edit Passed | - |
| FR-014 pickup sentence in delete preview | section_edit.cpp:343-345, :495 | core.section_edit Passed | sentence checked in core.section_edit |
| SC-001..SC-004 | as FR-003/004/005/006/011 | workspace.section_ops_undo, core.section_edit Passed | - |

No money, consent or egress path. Lost work: delete is undoable (one step, hash restored). No gap.
