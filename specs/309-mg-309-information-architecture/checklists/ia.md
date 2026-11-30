# Information Architecture Requirements Quality Checklist: MG-309

**Purpose**: Unit tests for the MG-309 requirements (completeness, clarity, consistency, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all five workspaces required to state purpose, primary tasks, regions, default panels and keyboard entry? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the complete list of global header elements enumerated, including draft/accepted state and durable revision? [Completeness, Spec §FR-003]
- [x] CHK003 - Are dialogs and unnamed message boxes (consent, extensions, compose wizard, recovery, unsaved changes) in scope of the capability map? [Coverage, Spec §Edge Cases]
- [x] CHK004 - Is keyboard access (workspace switching, level switching, command search) specified for every discovery path? [Gap, Spec §FR-011]
- [x] CHK005 - Are provider, key and consent surfaces required to remain reachable without being promoted into the default AI-first view? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK006 - Is "discoverable location" defined measurably (path text plus steps 0..3)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "orphan" defined precisely as an extracted object without a map row, and "stale" as a mapped name missing from source? [Clarity, Spec §FR-006]
- [x] CHK008 - Are the allowed workspace and level vocabularies closed sets? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the meaning of the Global pseudo-workspace distinguished from the five task workspaces? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Is the shared-state rule (one song, selection, history, transport) consistent with AutoCreator section 4 and the single workspace service of section 5? [Consistency, Spec §FR-004]
- [x] CHK011 - Are the presentation levels described as changing visibility only, never capability existence, everywhere they appear? [Consistency, Spec §FR-002, §Key Entities]
- [x] CHK012 - Do duplicate-control rules (alias rows) agree with the "no feature removed by hiding docks" decision? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-004 objectively verifiable by the checker and its negative self-test? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Is it stated that step counts are design targets, not measured user performance? [Clarity, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the behaviour defined when the MG-302 inventory is absent, present, or unreadable? [Coverage, Spec §FR-007]
- [x] CHK016 - Is the behaviour defined when a new naming helper appears in the studio source? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are lock, revision and draft/accepted invariants stated as unaffected by workspace or level switches? [Gap, Spec §FR-013]

## Non-Functional, Privacy and Evidence

- [x] CHK018 - Is it explicit that the feature makes no network access and no GUI behaviour change? [Non-Functional, Spec §Assumptions, Plan §Constraints]
- [x] CHK019 - Is each IA decision required to cite a verified source in S380..S399 or an approved Round 3 decision? [Traceability, Spec §FR-010]
- [x] CHK020 - Is the concurrent MG-302..308 divergence recorded with a concrete re-verification hook? [Dependency, Spec §Assumptions]

## Notes

- Gaps found during generation were resolved in the spec by adding FR-011 (keyboard paths), FR-012 (provider/consent surfaces reachable, not promoted) and FR-013 (lock/revision invariants unaffected by view changes).
- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; doc artefacts cross-checked against their checker output (0 defects) and the source code they reference.
