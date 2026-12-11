# Security Requirements Checklist: MG-1154 untrusted musical-text and tool-output boundary

**Purpose**: Unit tests for the requirements on the free-text boundary: coverage of fields, observables of "no effect", typed-data equivalence, test safety and scope limits
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [ ] CHK001 - Is every effect that free text must not cause listed (state, locks, approvals, consent, provider, budget, settings, tool call, request, file write, process)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the location and format of the one versioned free-text list named? [Gap, Spec §FR-003]
- [ ] CHK003 - Is the set of schemas the coverage walk reads defined precisely, including which published schemas are out of scope and why? [Completeness, Spec §FR-006]
- [ ] CHK004 - Are the MIDI text meta event types in scope enumerated? [Completeness, Spec §FR-006]
- [ ] CHK005 - Are the observables used to show "unchanged" (revision, lock set, call log, spy counts) named for every case? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 - Is "typed allowed data" defined with its three kinds and the approval and lock checks it passes? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "same result" for typed parts defined as a byte comparison of a named output? [Clarity, Spec §FR-005, SC-002]
- [ ] CHK008 - Is it clear that the boundary is structural and adds no keyword detection or warning? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK009 - Is "plant text in every listed field" (FR-004) consistent with list rows that are out of scope? [Consistency, Spec §FR-004, FR-006]
- [ ] CHK010 - Does FR-008's MCP/CLI coverage agree with Clarification 3 (the client's typed MCP call keeps its own checks)? [Consistency, Spec §FR-008]
- [ ] CHK011 - Is the stand-in spy before MG-1078 consistent with the rule that the recording evidence uses the real spy? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001..SC-003 measurable as counts from the test output? [Measurability, Spec §SC-001..003]
- [ ] CHK013 - Is the failure output for an unlisted field specified (fails by name)? [Acceptance Criteria, Spec §FR-006, US3]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are long text, nested valid MGL/JSON inside text, Unicode controls and reply-with-only-text cases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is what happens when a planted case does change state (a product defect) stated? [Gap, Exception Flow]

## Non-Functional and Safety

- [ ] CHK016 - Are mock-only, no key read, no network and 0 USD stated for the test? [Non-Functional, Spec §Edge Cases]
- [ ] CHK017 - Is non-interference with MG-1080 redaction stated? [Dependency, Spec §FR-007]
- [ ] CHK018 - Is the curated tool registry's read/analyze/propose limit stated as unchanged? [Assumption, Spec §Assumptions]
