# Security Requirements Checklist: MG-1154 untrusted musical-text and tool-output boundary

**Purpose**: Unit tests for the requirements on the free-text boundary: coverage of fields, observables of "no effect", typed-data equivalence, test safety and scope limits
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Is every effect that free text must not cause listed (state, locks, approvals, consent, provider, budget, settings, tool call, request, file write, process)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the location and format of the one versioned free-text list named? [Gap, Spec §FR-003]
- [x] CHK003 - Is the set of schemas the coverage walk reads defined precisely, including which published schemas are out of scope and why? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the MIDI text meta event types in scope enumerated? [Completeness, Spec §FR-006]
- [x] CHK005 - Are the observables used to show "unchanged" (revision, lock set, call log, spy counts) named for every case? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "typed allowed data" defined with its three kinds and the approval and lock checks it passes? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "same result" for typed parts defined as a byte comparison of a named output? [Clarity, Spec §FR-005, SC-002]
- [x] CHK008 - Is it clear that the boundary is structural and adds no keyword detection or warning? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK009 - Is "plant text in every listed field" (FR-004) consistent with list rows that are out of scope? [Consistency, Spec §FR-004, FR-006]
- [x] CHK010 - Does FR-008's MCP/CLI coverage agree with Clarification 3 (the client's typed MCP call keeps its own checks)? [Consistency, Spec §FR-008]
- [x] CHK011 - Is the stand-in spy before MG-1078 consistent with the rule that the recording evidence uses the real spy? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-003 measurable as counts from the test output? [Measurability, Spec §SC-001..003]
- [x] CHK013 - Is the failure output for an unlisted field specified (fails by name)? [Acceptance Criteria, Spec §FR-006, US3]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are long text, nested valid MGL/JSON inside text, Unicode controls and reply-with-only-text cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is what happens when a planted case does change state (a product defect) stated? [Gap, Exception Flow]

## Non-Functional and Safety

- [x] CHK016 - Are mock-only, no key read, no network and 0 USD stated for the test? [Non-Functional, Spec §Edge Cases]
- [x] CHK017 - Is non-interference with MG-1080 redaction stated? [Dependency, Spec §FR-007]
- [x] CHK018 - Is the curated tool registry's read/analyze/propose limit stated as unchanged? [Assumption, Spec §Assumptions]

## Re-run additions (2026-12-10, Skill tool)

- [x] CHK019 - Is the rule for a planted case that does change state (fix the product path, never weaken the test, name it in evidence) stated as a requirement? [Exception Flow, Spec §FR-009]
- [x] CHK020 - Are the MCP and CLI surfaces through which free text arrives named in a requirement, not only in a clarification? [Coverage, Spec §FR-008]
- [x] CHK021 - Is it stated that the boundary claim does not depend on the existing MG-489 marker screen? [Clarity, Spec §Assumptions, FR-008]
- [x] CHK022 - Is the "twin without the free text" defined for musical text that is content (for example a track name) rather than a comment? [Clarity, Spec §FR-005]
- [x] CHK023 - Is a reason required on every `excluded` list row? [Completeness, Spec §FR-003]
