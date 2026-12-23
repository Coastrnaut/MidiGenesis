# Offline and Privacy Requirements Checklist: Running studio work follows Offline (MG-4227)

**Purpose**: Unit tests for the requirements of MG-4227 (privacy and offline behaviour), reviewed before analyze and implement
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement-quality item met in the committed spec; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are both callers that hand their own provider into a run (the song flow's generation and a resumed run) named in the requirements? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all studio places that make a provider for a run or a check listed for the live network check? [Completeness, Spec §FR-005]
- [ ] CHK003 - Are both studio entry points of a factory run (the Ask view and the Run page) covered by the factory requirement? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is the exact status wording for an Offline stop and for any other network change specified? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is "the run ends" defined by what stops (the request in flight, further roles and tool rounds) and what stays (arrived proposals)? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is it clear which network change ends a run (settings that differ from those noted at the start) and which does not (equal settings)? [Clarity, Spec §FR-002, §FR-003]

## Requirement Consistency

- [ ] CHK007 - Are the no-resend rules consistent across the run stop, the factory refusal and the live check? [Consistency, Spec §FR-002, §FR-006, Clarifications]
- [ ] CHK008 - Is the refusal code the same (net.offline, with MG-4104's message) for the factory route and the live check? [Consistency, Spec §FR-005, §FR-006, contracts/offline-stops-running-work.md]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Is the case of a factory call already running when Offline is chosen addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is a network change written by another window (no signal here) addressed for both layers? [Coverage, Clarifications]
- [ ] CHK011 - Is it stated that command-line factory runs are not changed, so running lanes are not affected? [Scope, Spec §US3, §FR-006]

## Privacy, Test Safety and Dependencies

- [ ] CHK012 - Do the requirements state that tests use scripted mocks or the stand-in program only, with no network and only a key invented at run time? [Privacy, Spec §FR-007]
- [ ] CHK013 - Is the dependency of User Story 2 on MG-2335 stated, together with the rule that MG-4227 is recorded only when both layers are gated? [Dependency, Spec §Assumptions, Recording]
- [ ] CHK014 - Is each success criterion measurable as a count or a time limit? [Measurability, Spec §SC-001..SC-006]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.
