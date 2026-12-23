# Converge: MG-2516 (speckit-converge, 2026-12-22, batch P)

Outcome: three test gaps found and closed (T009-T011 in tasks.md Phase 6). Checked 7 FR, 4 SC and the acceptance
scenarios. Test: backlog.r8_243.ac01 (`summary_support_check`).

| Item | Met by (code: src/orchestration/proposal_detail.cpp) | Test (tests/core_standalone/summary_support_check.cpp) | Gap |
|------|------------------------------------------------------|--------------------------------------------------------|-----|
| FR-001 | :330-342 every finding checked and labelled | :129-134 six findings, four supported | none |
| FR-002 | :335 a finding with a track needs a changed note on that track in its bar; without a track, any changed note in the bar | :131-134; :194-197 | none |
| FR-003 | :336-339 the two reasons | :132-133, :196-197 | none |
| FR-004 | :343 summarySupported is false when no note changed and a summary or findings were recorded; :410 the whole-summary line | :155-159 the detail with no changed notes carries the whole-summary line; :200-224 a result that changes no note cannot be stored (ws.service.noop, no event written) | was a gap: the case was only built by hand. A stored no-change result cannot exist, so T009 checks that refusal, and the hand-built detail stays where the whole-summary rule is shown. FR-004 and US1 scenario 4 now say so. Fixing T009 found a product fault: the refusal left a draft branch behind. src/workspace/workbench_bridge.cpp now refuses before the branch is created (MG-331). The other refusals that can follow the branch are MG-4109 |
| FR-005 | :404-410 marks only unsupported lines, one count line, the whole-summary line | :136-140, :151-152; :170-181 byte identity: the fully supported text equals the marked text minus its mark lines, and the text with no summary equals the detail without checks (T010) | was a gap: byte identity was unchecked; closed by T010 |
| FR-006 | the check reads only | :129, :193, :221 event counts unchanged | none |
| FR-007 | :409 "this compares the summary with the notes, it does not judge the music" | :139 | none |
| SC-001 | as FR-001..003 | :184-198 the spec's fixture: one Bass note in bar 1; findings Bass bar 1, Drums bar 1, bar 4; 1 of 3 supported with the two reasons (T011) | was a gap: the spec's fixture was missing; closed by T011 |
| SC-002 | as FR-005 | :170-181 | none (T010) |
| SC-003 | as FR-006 | :129 | none |
| SC-004 | planted faults | :227-245 a track-blind check and MG-455 reverted are both caught (2 of 2) | none |

Low observation, not a gap: a finding whose summary text is empty is counted but not shown. That is MG-455's behaviour.
