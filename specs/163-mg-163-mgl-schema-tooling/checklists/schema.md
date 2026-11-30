# Schema Tooling Requirements Quality Checklist: MG-163 MGL schema tooling

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all field groups of contract §3 and the §9.1-§9.5 additions required to appear in the schema? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the pinned items (identifier, revision, canonical text form, hash) and their change procedure specified? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Is the per-example proof sequence (load, preview, compile twice, format, schema) fully specified? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK004 - Are the constructs the example set must cover enumerated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "the schema never rejects a loadable plan" defined over an explicit corpus? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK006 - Are the rules the schema deliberately does not express listed? [Clarity, Spec §Edge Cases, §Clarifications]
- [x] CHK007 - Is the supported subset of schema keywords and the behaviour for unsupported ones defined? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "concise" quantified for examples and the reference? [Clarity, Spec §Clarifications, research]

## Requirement Consistency

- [x] CHK009 - Is the title length rule consistent between the loader (bytes) and the schema (code points), and documented? [Consistency, research R-163-1]
- [x] CHK010 - Are value patterns required to agree with the language's notation checks? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK011 - Can "schema version/hash pinned" be verified objectively by an automated test? [Measurability, Spec §SC-003]
- [x] CHK012 - Can "examples tested by compiler" be verified per example with determinism? [Measurability, Spec §SC-002]
- [x] CHK013 - Is drift between generated output and checked-in copies detected independently of line endings? [Measurability, Spec §FR-008, §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are recursive harmony groups, maximal plans and legacy version-0 documents addressed? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Are CLI error paths (usage, unwritable output) specified? [Exception Flow, contracts]

## Non-Functional, Security and Licensing

- [x] CHK016 - Is it stated that `$schema`/`$id` URIs are identifiers only and nothing is fetched (offline default)? [Security, plan §Constraints]
- [x] CHK017 - Are new third-party dependencies excluded? [Dependency, plan]
- [x] CHK018 - Is the originality/provenance of every example required and recorded? [Licensing, Spec §Assumptions, research]
- [x] CHK019 - Is the absence of lock-related behaviour (schema tooling never edits a composition) explicit? [Gap]

## Evidence and Regression

- [x] CHK020 - Are evidence expectations (red phase, Debug/Release/core gates, raw logs) defined? [Traceability, plan]
- [x] CHK021 - Are historical fixtures and contracts required to remain unchanged (contract gains a versioned section only)? [Regression, Spec §FR-010]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked that $schema/$id are identifiers only (nothing fetched), the pinned hash procedure and the original-example provenance; schema tooling has no composition parameter, so it cannot edit locked material (CHK019).
