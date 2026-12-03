# Requirements Quality Checklist: Song and album guide (MG-640)

**Purpose**: Reviewer audit of the MG-640 requirements (reachable steps, docs check, no quality claims, regression,
locks/revisions, network, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-03
**Depth**: Standard; **Audience**: reviewer (lead) before merge

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is done. Items are left
unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all production-strategy stages (S0-S8 and S1.5) required to appear as steps in the chapter? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "reachable command or tool" defined precisely enough (which tools, which catalogues) to be decided mechanically? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK003 - Are the album steps (bible, track list, sequencing, checks, metrics, export) each listed as requirements? [Completeness, Spec §US2]
- [x] CHK004 - Is the generated reference block's content and staleness rule specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Are the required policy statements enumerated, not left to judgement? [Clarity, Spec §FR-007]
- [x] CHK006 - Is the quality-claim denylist defined (or referenced) so a reviewer can tell what is forbidden? [Clarity, Spec §FR-008, research R4]

## Requirement Consistency

- [x] CHK007 - Do the consent, fallback and resend statements match CLAUDE.md and the Round 4 owner amendment word for word in meaning? [Consistency, Spec §FR-007]
- [x] CHK008 - Are budget figures consistently labelled estimates in spec, plan and assumptions? [Consistency, Spec §FR-012]
- [x] CHK009 - Is the pending-feature list identical in spec, plan and research? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001..SC-005 each be decided by the checker or ctest output alone? [Measurability, Spec §SC]
- [x] CHK011 - Is the self-test required to cover every defect class at least once? [Coverage, Spec §FR-010]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the behaviour defined when a product tool is missing or a catalogue cannot be read (usage error, never a pass)? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the behaviour defined when a pending feature merges before the guide is updated? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are failure paths a user meets (refused plan, failed gate, stale album revision, uncertain request) described as requirements for the chapter? [Coverage, Gap]

## Human control, locks and revisions

- [x] CHK015 - Does the spec require the chapter to state approvals, locks and stale-revision refusal? [Completeness, Spec §FR-013]
- [x] CHK016 - Is it explicit that assistants cannot change the album or approve proposals? [Clarity, Spec §FR-013]

## Non-functional: network, privacy, durability, keyboard, evidence

- [x] CHK017 - Is "no network, no provider, no key files" required of the checker itself? [Completeness, Spec §NFR-001]
- [ ] CHK018 - Is the durability rule (save before send, no automatic resend on reopen) part of the required statements? [Coverage, Spec §FR-007]
- [x] CHK019 - Is a keyboard route required for studio steps? [Coverage, Spec §FR-014]
- [x] CHK020 - Is the checker's runtime bound specified? [Measurability, Spec §NFR-003]
- [x] CHK021 - Are evidence logs (red and green phase) required in a fixed location? [Traceability, plan, tasks]

## Regression, dependencies and assumptions

- [x] CHK022 - Is it required that the existing `docs.check` keeps passing with the new page? [Coverage, Spec §FR-011]
- [x] CHK023 - Is the divergence from predecessor MG-639 documented? [Assumption, Spec §Assumptions]
- [x] CHK024 - Is the boundary with research (no docs/lab edits; cite, do not copy) stated? [Dependency, Spec §Non-goals]
