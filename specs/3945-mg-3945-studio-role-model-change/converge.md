# Outside converge: MG-3945

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **gaps**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window Revision tab (src/gui/compare_dock.cpp:100 creates RevisionRequestPanel(s.song, p) with no
sender; no product code calls RevisionRequestPanel::setSender, src/gui/revision_request_panel.cpp:140).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 "Role model change" area | Revision tab -> panel area revision_request_panel.cpp:109-114; filled in previewText :226-228 when the person picks the provider route and types profile and model | test_role_model_change_panel (tier_gate) Passed (areaNamesTheChange) | accessible name "Role model change" checked |
| FR-002 core's line unchanged | :228 modelChangeLine -> orch::roleModelChange | same, Passed | line equals core text, checked |
| FR-003 / FR-003a gate before any send | modelChangeGate :216-219 is called in submit() only after the no-sender refusal :253-254; in the studio there is never a sender, so a provider request always stops at "Not saved: no provider is set up for revisions here. Use a typed edit offline." **Not reached from a product entry point** | test_role_model_change_panel Passed (unseenChangeSendsNothing, with a test sender) | gate status text checked only with a test sender |
| FR-004 unchanged line sends as before | same: test-only | same, Passed | - |
| FR-005 sends/switches/resends nothing itself | no product send path exists | same, Passed | - |
| SC-001 | as FR-001/002 | Passed | checked |
| SC-002 0 calls on unseen change | test-only (as FR-003) | Passed | - |
| SC-003 resend with another model refused once | test-only (as FR-003) | Passed | - |
| SC-004 old panel test unchanged | - | test_revision_request_panel (tier_gate) Passed | - |

Gaps: 1 (medium, "not reached"): FR-003/FR-004, SC-002/SC-003 are reached only in tests because the studio's panel has
no provider sender. Already recorded as the unticked Phase 6 Convergence task T010 (wiring the sender is MG-505's route,
now MG-4568); no new task appended, to avoid a duplicate. Money/egress: no send is possible from the studio panel today,
so the gap cannot cause an unseen paid send; it means the promised check is not yet live for a person.
