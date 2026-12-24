# Outside converge: MG-2547

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome converged (0 gaps)

Chains to the changed promotion (src/workspace/candidate_promotion.cpp:80 commitPromotion -> :100-101
`person.promote(..., staged.provider)`; service allows a provider label only on a promote merge, src/workspace/service.cpp:580):
- "W" studio Edit > Promote candidate... (src/gui/mainwindow.cpp:1111 -> promoteCandidateInteractive :3296) ->
  StudioDocument::acceptPromotion (src/gui/document.cpp:1310) -> commitPromotion (:1315).
- "C" `midigenesis_ws studio branch merge/promote` (src/cli/studio/studio_branch.cpp:323) and `studio proposals accept`
  -> runMergeAction -> commitPromotion (src/workspace/merge_action.cpp:296).
- History reader: `studio song lineage` (src/cli/studio/studio_song_reports.cpp:96, :159) -> phraseLineage.
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.r8_274.ac01 (tests/core_standalone/promotion_credit_check.cpp,
tests/workspace_alternatives.cmake:163-170); unchanged: core.workspace_candidate_promotion_standalone (MG-388),
core.selective_acceptance_standalone (MG-508), backlog.mg_3048.ac01_phrase_lineage, ac01_lineage_in_export,
ac02_history_closed, ac02_false_lineage_refused (MG-3048), core.workspace_revision_metadata_standalone.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 promoted version keeps the candidate's provider label | W, C -> candidate_promotion.cpp:100-101 | backlog.r8_274.ac01 (meta->provider == candidate's, :81); tier_gate; Passed | n/a | no |
| FR-002 author person, operation merge, parents, candidate hash | W, C | backlog.r8_274.ac01; tier_gate; Passed | n/a | no |
| FR-002a only a promote merge may carry a label | service.cpp:580 | backlog.r8_274.ac01 (direct merge with provider refused, `ws.service.provider`); Passed | refusal message (code checked) | no |
| FR-003 no label in, no label out | W, C | backlog.r8_274.ac01 (:81 "names a model"); Passed | n/a | no |
| FR-004 phrase history shows the model on the promotion step | `studio song lineage` -> phraseLineage | backlog.r8_274.ac01 (phraseLineage :89, library, not through the command); Passed | n/a | no |
| FR-005 stored songs replay unchanged | n/a (no rewrite; old versions keep no label) | core.workspace_revision_metadata_standalone, backlog.mg_3048.*; Passed | n/a | no |
| FR-006 planted passed behaviour caught, offline | test only | backlog.r8_274.ac01 (planted-passed-promotion; plant turned it red, tasks T006/T008); Passed | n/a | no |
| SC-001 4 of 4 scenarios, planted caught | as above | backlog.r8_274.ac01; Passed | n/a | no |
| SC-002 MG-388, MG-508, MG-3048 tests unchanged | n/a | core.workspace_candidate_promotion_standalone, core.selective_acceptance_standalone, backlog.mg_3048.* (4); tier_gate; Passed | n/a | no |
