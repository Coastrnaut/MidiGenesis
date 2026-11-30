# Register Requirements Quality Checklist: MG-140 Research intake and source registry

**Purpose**: Unit tests for the MG-140 requirements (citation verifiability, field completeness, feature coverage, offline default, license honesty, evidence/regression)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. `/speckit-implement` reads but does not modify these markers.

## Requirement Completeness

- [x] CHK001 - Are all required per-source fields enumerated, including verification route and level? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the minimum source count stated as a number and tied to "reviewed" per the clarification? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 - Are requirements defined for recording unverifiable candidates separately from counted sources? [Completeness, Spec §FR-004]
- [x] CHK005 - Is preservation of the existing initial survey explicitly required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "well-formed URL" defined with objective criteria (scheme, host, no whitespace) and a DOI pattern? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK007 - Is the allowed set of verification levels explicitly listed? [Clarity, Clarifications]
- [x] CHK008 - Is "forbidden clearance language" defined by an explicit phrase list that still permits negative disclaimers? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK009 - Is the format of a "no external source needed" rationale specified so it can be checked mechanically? [Clarity, Spec §FR-003, Gap]

## Requirement Consistency

- [x] CHK010 - Is the register file name consistent between the spec assumptions and the initial survey's earlier suggested name? [Consistency, Spec §Assumptions]
- [x] CHK011 - Are the active ID range (MG-137..MG-301, 165 IDs) and coverage success criterion consistent? [Consistency, Spec §SC-002, Clarifications]
- [x] CHK012 - Is consistency between a source's "informs" list and the feature map required? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK013 - Are the negative cases enumerated so each one maps to a measurable failure? [Measurability, Spec §SC-004]
- [x] CHK014 - Is the native test-suite integration criterion stated with the exact test group? [Measurability, Spec §SC-005]

## Scenario & Edge Case Coverage

- [x] CHK015 - Are living-document (API/MCP) re-verification obligations specified? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are malformed or missing register file behaviours specified? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are conflicting/opposing findings required to be recorded rather than omitted? [Coverage, Spec §Edge Cases]

## Non-Functional (offline, license, provenance)

- [x] CHK018 - Is the prohibition on network access by the check stated as a requirement? [Security, Spec §FR-007]
- [x] CHK019 - Are prohibitions on committing PDFs, copyrighted text and third-party code explicit? [Compliance, Spec §FR-009]
- [x] CHK020 - Are license incompatibilities of reference software (GPL, non-commercial, unlicensed) required to be flagged? [Compliance, Spec §FR-002, Gap]

## Dependencies & Assumptions

- [x] CHK022 - Is the protected-files list (ledger, README, gate scripts, C++ sources) stated? [Dependency, Spec §FR-010]

## Notes

- Generated autonomously (depth Standard, audience reviewer).
- Lead reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): each item checked against spec.md and the mechanical enforcement in scripts/research_check.py (field set, verification levels, excluded list, clearance-language guard, informs/feature-map consistency, Markdown/JSON drift) and its 30 negative tests; all 22 satisfied.
