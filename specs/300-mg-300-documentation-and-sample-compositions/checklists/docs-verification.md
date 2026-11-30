# Docs Verification Requirements Checklist: MG-300 Documentation and sample compositions

**Purpose**: Unit tests for the requirements of the documentation checker, count sources, sample provenance, offline behaviour and the removed-model rule
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. Generated items are left unchecked for the reviewer.

## Requirement Completeness

- [x] CHK001 Is the documentation set that the checker scans enumerated exhaustively, including which historical documents are excluded? [Completeness, Spec §Key Entities, Assumptions]
- [x] CHK002 Are all five count kinds and the exact product tool that reports each one specified? [Completeness, Spec §Clarifications, FR-004]
- [x] CHK003 Are requirements defined for which generated reference pages must equal tool output (quick reference, coverage matrix, schema)? [Completeness, Spec §FR-005]
- [x] CHK004 Are the fields of the sample manifest (command, seed, SHA-256, size) all required? [Completeness, Spec §FR-008]
- [x] CHK005 Does the spec name every guide that must be refreshed and what "current main" must cover (providers, MCP, MGL, instrument preview, visual feed)? [Completeness, Spec §FR-011, US6]
- [x] CHK006 Are requirements for features still landing in parallel (marked pending rather than described) stated? [Gap, Spec §Assumptions]

## Requirement Clarity

- [x] CHK007 Is the expected-output matching rule (ordered subsequence, `...` wildcard, stdout/stderr combination, whitespace normalisation) unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK008 Is "removal context" defined by an explicit word list rather than judgement? [Clarity, Spec §Clarifications, FR-006]
- [x] CHK009 Is the anchor slug rule specified precisely enough to reproduce, including duplicates and punctuation? [Clarity, Spec §Edge Cases]
- [x] CHK010 Is "fresh scratch directory" defined, including what is copied in and whether state is shared between blocks? [Clarity, Spec §US1, Edge Cases]

## Requirement Consistency

- [x] CHK011 Is the removed-model term list required to have a single source shared with the MG-138 active-scope check? [Consistency, Spec §US3 scenario 2]
- [x] CHK012 Are sample size limits consistent between the clarification (64 KiB) and SC-005? [Consistency]
- [x] CHK013 Are the counts quoted in refreshed prose required to use count markers wherever the number is a current catalog total? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK014 Are minimum coverage numbers for verified commands and documents measurable (SC-001)? [Measurability, Spec §SC-001]
- [x] CHK015 Is the negative self-test required to cover every listed defect class with a minimum count? [Measurability, Spec §FR-010, SC-006]
- [x] CHK016 Is the runtime budget of the full check quantified? [Measurability, Spec §SC-007]

## Scenario and Edge Case Coverage

- [x] CHK017 Are failure outcomes defined when a required tool is missing or not executable (distinct exit, never pass)? [Coverage, Spec §US1 scenario 4]
- [x] CHK018 Are requirements defined for non-zero documented exit codes? [Coverage, Spec §Clarifications]
- [x] CHK019 Is the maintainer flow for intentionally regenerating a drifted sample specified, including review? [Coverage, Spec §US5 scenario 4]
- [x] CHK020 Are links inside fenced code blocks and external links explicitly excluded? [Edge Case, Spec §Edge Cases, US4]

## Non-Functional: offline, security, provenance

- [x] CHK021 Is "no network connection" stated for the checker, including the MCP count query (stdio only)? [Security, Spec §FR-009]
- [x] CHK022 Is the prohibition on reading credential or key files explicit? [Security, Spec §FR-009]
- [x] CHK023 Is arbitrary command execution from documentation explicitly forbidden (only product tools, no shell)? [Security, Spec §FR-002]
- [x] CHK024 Are sample provenance requirements (product engines only, no copied music, no artist imitation) stated and verifiable? [Provenance, Spec §US5 scenario 3]
- [x] CHK025 Are user-profile paths banned from documented examples and expected output? [Gap, Assumption: repo hygiene rule]

## Dependencies and Assumptions

- [x] CHK026 Is the assumption that the lead reruns the checker after later merges documented with the exact command? [Assumption, Spec §Assumptions]
- [x] CHK027 Is the dependency on built tool locations (Release tree paths) kept out of the requirements and passed as arguments? [Dependency, Spec §FR-001]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; docs checker sections, verified example blocks and sample hashes cross-checked.
