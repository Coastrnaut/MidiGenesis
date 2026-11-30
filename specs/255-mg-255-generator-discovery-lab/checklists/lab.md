# Discovery Lab Requirements Checklist: MG-255 Generator discovery lab

**Purpose**: Release-gate review of requirement quality for research cycles, isolation, review/promotion and data-only inputs
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: Reviewer-owned (lead). `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads this state but never changes it.

## Requirement Completeness

- [x] CHK001 - Are all stages of a research cycle (brief, batch, checks, measurement, ranking, shortlist, review, promotion) specified with their inputs and outputs? [Completeness, Spec §FR-001..FR-008]
- [x] CHK002 - Are the fields of a candidate's provenance enumerated so a candidate can be regenerated without the report's code path? [Completeness, Spec §US1, Data model]
- [x] CHK003 - Are the automated candidate checks (validity, determinism, provenance) each defined with a failure status and reason? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the content of a documented cycle (files and their roles) fully specified? [Completeness, Spec §Clarifications, §FR-011]

## Requirement Clarity

- [x] CHK005 - Is "successful cycle" defined objectively (every target band met by at least one valid candidate)? [Clarity, Spec §FR-006]
- [x] CHK006 - Is the parameter sampling and enumeration order specified precisely enough to reproduce a batch? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "no unchecked executable code" translated into concrete refusals and absent capabilities? [Clarity, Spec §FR-009]
- [x] CHK008 - Is the role of "Claude-assisted" bounded to authorship provenance with no model or network call in the lab? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 - Are target bands and objective values consistent with the MG-273/MG-274 definitions they reuse? [Consistency, Research §Decision 2]
- [x] CHK010 - Is the shortlist near-duplicate threshold consistent with the MG-253 constant? [Consistency, Spec §Clarifications]
- [x] CHK011 - Do the bounds in FR-010 match the data-model ranges? [Consistency, Spec §FR-010, Data model]

## Acceptance Criteria Quality

- [x] CHK012 - Is "at least five documented successful research cycles" measurable by an automated check with an explicit count? [Measurability, Spec §SC-001]
- [x] CHK013 - Is reproduction of promoted presets measurable (fingerprint equality)? [Measurability, Spec §SC-002]
- [x] CHK014 - Is the minimum number of negative fixtures and their codes stated? [Measurability, Spec §SC-003]

## Review, Promotion and Isolation

- [x] CHK015 - Is it explicit that reviews in committed cycles are agent reviews and not owner approvals? [Honesty, Spec §Assumptions, Constitution VI]
- [x] CHK016 - Are refusal cases for promotion (failed checks, not shortlisted, not reviewed, unsuccessful cycle) all specified? [Coverage, Spec §FR-008]
- [x] CHK017 - Is it specified that promotion cannot alter strategies, registry, defaults, fixtures or the baseline, and how this is demonstrated? [Isolation, Spec §US2, §FR-012]
- [x] CHK018 - Is it specified that no product path reads promoted presets implicitly? [Isolation, Spec §FR-008, Constitution III]

## Edge Cases

- [x] CHK019 - Are refused strategies, unknown metric values, unsuccessful cycles and insufficient calibration bands covered? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is truncation by budget reported (combinations not evaluated)? [Edge Case, Spec §Clarifications]

## Offline, Dependencies and Claims

- [x] CHK021 - Is the offline default stated with no network, model or process access in the lab path? [Constitution II/III, Spec §FR-009]
- [x] CHK022 - Is it stated that no new dependency or license obligation is introduced? [Dependency, Plan §Technical Context]
- [x] CHK023 - Are report disclaimers required and are perceptual/quality claims excluded? [Constitution VI, Spec §FR-007]
- [x] CHK024 - Are cited sources limited to existing register entries used for lineage only? [Provenance, Research §Sources]

## Evidence and Regression

- [x] CHK025 - Are regression requirements (catalog fixtures, MCP goldens, 118 baseline) named with tests? [Regression, Spec §FR-012, §SC-005]
- [x] CHK026 - Is a red-phase evidence requirement and a core-only proof required? [Constitution V, Plan §Summary]

## Notes

- Generated autonomously with defaults: audience lead reviewer, depth release gate.
- All items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked typed pipeline stages with per-stage seeded streams and lock-aware transactional apply, the discovery lab's deterministic enumeration with honest unsuccessful cycles kept, and the Generators dock (preview identical to apply, one undo step, accessible names and keyboard shortcuts on every control).
