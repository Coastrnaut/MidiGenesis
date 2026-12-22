# Privacy and Consent Requirements Quality Checklist: Personal details in the brief

**Purpose**: Unit tests for the requirements of MG-3450 (detection kinds, no silent change, no unredacted logs, refusal before send, keyboard access)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all four detection kinds (name, health, place, contact) defined with their cues? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the suggestion text for each kind stated exactly? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the four choices and the effect of each on the sent text defined? [Completeness, Spec §FR-004]
- [x] CHK004 - Is it stated which sends carry the sentence and are therefore covered (AI brief and Write)? [Completeness, Spec §FR-001]
- [x] CHK005 - Is the content of the run record for a reviewed send defined, including the case with no findings? [Completeness, Spec §FR-007a]

## Requirement Clarity

- [x] CHK006 - Is "never alter the brief without the person's choice" stated as a testable rule (Keep byte-identical, Sanitise spans only)? [Clarity, Spec §FR-004, §SC-003]
- [x] CHK007 - Is the binding of a Keep to one exact sentence defined (sha256), and its life (the run)? [Clarity, Spec §FR-005]
- [x] CHK008 - Is the refusal code named and its timing (before any transport call) stated? [Clarity, Spec §FR-005]
- [x] CHK009 - Is "logged unredacted" turned into a measurable rule (counts and kinds only, no words)? [Clarity, Spec §FR-007, §SC-004]

## Requirement Consistency

- [x] CHK010 - Do the clarification on "called" and FR-001's name cues agree? [Consistency, Spec §Clarifications, §FR-001]
- [x] CHK011 - Does the Write carry-over of a Keep agree between Clarifications, FR-005 and the user stories? [Consistency]
- [x] CHK012 - Is the default answer (Cancel) consistent between FR-003 and the acceptance scenario for closing the question? [Consistency, Spec §FR-003, US1-4]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are repeated and overlapping findings addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the re-scan after Sanitise and after Edit defined? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the offline path (no AI) stated to ask nothing? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is a clean musical brief's unchanged behaviour required and measurable? [Coverage, Spec §FR-006, §SC-001]

## Non-Functional (privacy, safety, access)

- [x] CHK017 - Is the scan required to be local, with no network, provider or file read? [Security, Spec §FR-009]
- [x] CHK018 - Are no-resend and no-silent-switch rules stated for a refused or cancelled brief? [Security, Spec §FR-008]
- [x] CHK019 - Are keyboard access and an accessible name required for the question, with no new Alt shortcut? [Accessibility, Spec §FR-010]
- [x] CHK020 - Is the limitation (cue-based scan can miss details) stated so the feature makes no false completeness claim? [Assumption, Spec §Assumptions]
- [x] CHK021 - Are test fixtures required to hold made-up details only? [Assumption, Spec §Assumptions, §SC-001]

## Notes

- Reviewed right after generation, before /speckit-analyze: 21/21 met after one spec fix (CHK020: FR-003 now
  says the question names the limitation of the cue-based check).
