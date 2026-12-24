# Outside converge: MG-4133

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window AI verbs panel (src/gui/studio_shell.cpp:1327 `new AiVerbPanel(s.song, "main", scroll)`) ->
reply -> keep through CandidateStore::store (src/generators/candidate_record.cpp:183-187) -> kept line
src/gui/ai_verb_panel.cpp:767 or refusal :740-741; Kept candidates panel (candidate_flow_panel) for apply/undo. CLI:
`midigenesis studio chart patch` stages a controller-only patch.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 controller/bend-only result kept | candidate_record.cpp:183 (`candidate.unchanged` only with no change kinds) | core.candidate_records (tier_gate) Passed; test_ai_verbs_gui (tier_gate) Passed; core.chart_patch, cli.studio.chart_patch (tier_gate) Passed | "Kept as candidate <id> (changes: controllers)" checked |
| FR-002 whole-result hash when non-note kinds change | :187 resultContent, verified on read :246, :320 | core.candidate_records Passed (distinct ids) | - |
| FR-003 read back, checked, applied, undone | candidate_flow_panel apply/undo, record check :246/:320 | core.candidate_records, test_ai_verbs_gui, test_candidate_flow_gui (tier_gate) Passed | - |
| FR-004 panel names the changed kinds | ai_verb_panel.cpp:767 | test_ai_verbs_gui Passed (controllers, bend, notes - T018) | checked |
| FR-005 refusal keeps the preview readable, Apply off, no resend | ai_verb_panel.cpp:740-741 | test_ai_verbs_gui Passed (candidate.duplicate case; storeThatCannotBeOpened, T020) | "Not kept (<code>): <reason>" and "The result could not be kept ... nothing is sent again." checked |
| SC-001 2/2 kept, applied, undone | as FR-001/003 | Passed | - |
| SC-002 no-change reply refused | :183; panel ai.verb.no_op | core.candidate_records, test_ai_verbs_gui Passed | - |
| SC-003 planted note-only comparison fails tests | process evidence (research.md R4) | - | - |
| SC-004 notes-only records keep id and hashes | :187 notesOnly -> empty resultContent; :171 field absent in older records | core.candidate_records Passed | - |
| SC-005 refused reply readable, request count unchanged | :740-741 | test_ai_verbs_gui Passed | checked |

Money/lost work: a paid reply that cannot be kept stays on screen with its reason and is not resent (FR-005, SC-005,
tested). Earlier Phase 7/8 Convergence tasks T017-T020 re-checked: present in code and passing. No gap.
