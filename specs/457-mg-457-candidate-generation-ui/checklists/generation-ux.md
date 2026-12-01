# Generation UX Requirements Checklist: MG-457 Candidate generation UI

**Purpose**: Reviewer audit of requirement quality for persistent variant jobs, visible limits, human control, privacy
and keyboard access (standard depth, lead review before gating).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; the agent does not tick these.

## Requirement Completeness

- [ ] CHK001 - Are the fields of a variant job (task, count, seeds, tracks, engine, limits, actor) all specified with ranges? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 - Is the ordering "job record stored before the first variant runs" stated as a requirement with a failure rule when storing fails? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every possible variant outcome (stored, refused, failed, not run with reason) enumerated? [Completeness, Spec §FR-005]
- [ ] CHK004 - Are requirements defined for what the panel shows when a project has no session or no selectable task? [Gap]

## Requirement Clarity

- [ ] CHK005 - Is the seed rule (base + index) unambiguous, including the upper bound of the seed range? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "limits visible" made concrete: which limits, which actual-use figures, and when (before, during, after)? [Clarity, Spec §FR-006]
- [ ] CHK007 - Is the meaning of a limit value of 0 defined for each limit (requests vs tokens vs time)? [Clarity, Spec §FR-001]
- [ ] CHK008 - Is "interrupted" defined in terms of durable records rather than in-memory state? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 - Are cumulative limits (FR-008a) consistent with the statement that continuing runs only missing variants (FR-008)? [Consistency]
- [ ] CHK010 - Is "unknown is never zero" stated consistently between the user story, FR-008a and SC-005? [Consistency]
- [ ] CHK011 - Do the read-only and paused-session refusals align with the MG-359/370 session rules they depend on? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [ ] CHK012 - Can SC-001..SC-005 be checked objectively with counted records, calls and hashes? [Measurability]
- [ ] CHK013 - Is "main branch head unchanged" defined precisely enough (byte-identical head revision) to verify? [Measurability, Spec §SC-004]

## Scenario Coverage

- [ ] CHK014 - Are recovery requirements specified for a crash between the start record and the result record? [Coverage, Recovery, Spec §Clarifications]
- [ ] CHK015 - Are requirements defined for a storage failure while saving a candidate (no false "saved" claim)? [Coverage, Exception Flow, Spec §Edge Cases]
- [ ] CHK016 - Is the provider-backed path (acknowledgement before rerunning an interrupted variant) specified separately from the offline path? [Coverage, Spec §FR-008]
- [ ] CHK017 - Are cancel semantics during a job (finished candidates kept, remaining rows recorded) specified? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [ ] CHK018 - Are identical results from different seeds addressed (no duplicate candidate, "same as" shown)? [Edge Case, Spec §US1]
- [ ] CHK019 - Are locked tracks and tracks outside the task scope addressed before any record is stored? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is the base revision used for variants (task's assigned base) specified when the branch head has moved? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK021 - Is "no generation work on the UI thread" captured as a requirement or constraint with its rationale? [Gap, Plan §Technical Context]
- [ ] CHK022 - Are privacy limits of stored records (ids, seeds, hashes, codes only; no prompts or provider text) stated? [Completeness, Plan §Constitution Check]
- [ ] CHK023 - Are keyboard reachability, accessible names/descriptions and text-only state cues required for every control? [Coverage, Spec §FR-012]
- [ ] CHK024 - Is "no network on reopen and no automatic resend" stated for both job loading and candidate listing? [Coverage, Spec §FR-007]

## Dependencies & Assumptions

- [ ] CHK025 - Are the reused services (MG-113, MG-359..363) named with the behavior relied on? [Dependency, Spec §Design basis]
- [ ] CHK026 - Is the assumption that shell placement belongs to MG-466 recorded and acceptable to the lead? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items left unchecked for the lead.
