# Reconnect Checklist: an armed track finds its MIDI input again

**Purpose**: Requirements-quality review of MG-1434 device matching, the armed condition, latency measurement, MG-521 compatibility and test evidence (reviewer: PR)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality satisfied, not that code is done. `/speckit-implement` reads these markers only.

## Requirement Completeness

- [ ] CHK001 - Is the condition under which a lost device may reopen itself fully stated (armed track, exact chosen name)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is what cancels a pending reconnect listed (other choice, none, off, disarm)? [Completeness, Spec §FR-006, §FR-007]
- [ ] CHK003 - Is the content of the reconnect status (device, track, latency or "not measured yet") specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "same name" defined so that a disambiguated duplicate ("Keys A (2)") does not match? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the latency measurement defined (what is subtracted, window size, statistic, unit, negative handling)? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK006 - Is the check interval for a returning device quantified? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK007 - Are FR-001 and FR-006 consistent with MG-521's explicit-choice rule (no reopen when unarmed)? [Consistency, Spec §User Story 2]
- [ ] CHK008 - Is the latency persistence rule (kept per name across reconnect, cleared on another choice) consistent between FR-004 and Clarifications? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Do SC-001 and SC-002 give countable outcomes (1 reopen, 0 other opens, latency equals the injected median)? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 - Do the acceptance scenarios cover both fail modes of the test (stays unmapped; maps to another name)? [Coverage, Spec §User Story 1]

## Edge Cases and Exceptions

- [ ] CHK011 - Is a busy device on return addressed? [Exception Flow, Spec §Edge Cases]
- [ ] CHK012 - Is the interaction with a take recording at the moment of loss addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are late messages from before the loss addressed? [Edge Case, Spec §Edge Cases]

## Assumptions and Evidence

- [ ] CHK014 - Is the evidence class stated (mock port and test clock, no hardware claim)? [Assumption, Spec §Assumptions]
- [ ] CHK015 - Is "maps to it again" defined for a studio with one MIDI input at a time? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is it stated that existing MIDI input and recording tests must pass unchanged? [Dependency, Spec §SC-003]
