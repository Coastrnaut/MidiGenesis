# Interaction Requirements Quality Checklist: Candidate chooser interactions (MG-1456)

**Purpose**: Requirements-quality review of archive order, recovered candidates, the staged register fix, the empty
state, permissions and panel words before tasks and implementation.
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sufficient; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 - Is the source of the archive (who builds it, who hands it to the browser) specified? [Completeness, Clarifications]
- [x] CHK002 - Are the fields shown per archive row named (place, how kept, version, similarity)? [Completeness, Spec §FR-001]
- [x] CHK003 - Is "recovered" defined by task state and session state rather than by wording? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the result of a promotion (branch name, head, what stays unchanged) specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the order in which register bands are tried documented? [Completeness, Clarifications]
- [x] CHK006 - Are all refusal cases of the register fix listed with "nothing stored"? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is "auditioning changes no branch" stated as measurable (heads and event count unchanged)? [Clarity, Spec §SC-001]
- [x] CHK008 - Is "pending proposal" defined (a draft branch version, promoted or discarded by the person)? [Clarity, Assumptions]
- [x] CHK009 - Is "lints clean" bounded to the band overlap finding of the fixed pair? [Clarity, Spec §FR-005]
- [x] CHK010 - Is "current selection" defined for the empty state, including no selection? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK011 - Do the promotion words in Clarifications and FR-004 agree (head = the candidate's stored version)? [Consistency]
- [x] CHK012 - Do the branch name patterns agree between Clarifications, FR-004/FR-005 and the contract? [Consistency]
- [x] CHK013 - Is it consistent that held drafts remain the waiting items and recovered items never appear there? [Consistency, Spec §FR-003, SC-002]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is an unreadable archive version covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a recovered candidate that changed since the inbox was read covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are taken branch names covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is a compile failure after the fix branch was made covered? [Exception Flow, Spec §Edge Cases]
- [x] CHK018 - Is the case of several band findings covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the "candidates exist" case of the empty-state action covered? [Coverage, Spec §US4]

## Permissions, Accessibility and Words

- [x] CHK020 - Is it specified who may promote and stage a fix, and who is recorded as author? [Security, Spec §FR-009]
- [x] CHK021 - Are visible words and Alt shortcuts specified for every new action, without clashes inside a panel? [Accessibility, Spec §FR-008]
- [x] CHK022 - Is state shown as words rather than colour alone? [Accessibility, Spec §FR-008]
- [x] CHK023 - Is it stated that generation itself (and any provider contact) stays with the host? [Dependency, Assumptions]

## Notes

- Test names (gui.candidate_browser.archive_order, gui.approval_inbox.recovered_separate,
  core.findings.stage_register_fix, gui.candidate_browser.empty_starts_generation) are product-facing names.
