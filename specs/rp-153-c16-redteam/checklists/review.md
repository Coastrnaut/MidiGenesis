# Requirements Review Checklist: RP-153 Red team C16

**Purpose**: Unit tests for the red-team requirements (blindness, preregistration, logging, screening, verification,
audit, output schema)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement's writing quality satisfied; it does not mean the
work is done. `/speckit-implement` reads checklist state but does not change markers.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated exactly (fields of C16.json and scope.md) so that any other read is identifiable as a breach? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation written for every reason R1..R4 and for the claim level? [Completeness, Spec §Negations]
- [ ] CHK003 - Does each reason have >= 8 preregistered queries including failure, null-result, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are all required fields of an evidence entry listed? [Completeness, FR-005, Key Entities]
- [ ] CHK005 - Are the Phase 2 audit inputs (C16.json, review files, argument node, counterarguments section) enumerated? [Completeness, FR-007]

## Requirement Clarity

- [ ] CHK006 - Is `direct` defined for this music claim (symbolic measurement only) with the treatment of audio and perception studies stated? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are stance categories (opposes/supports/mixed/irrelevant) defined against the reason text? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is "top hits" defined (source ranking, 20 Crossref + 10 DataCite per query)? [Clarity, Spec §Clarifications, Assumptions]

## Requirement Consistency

- [ ] CHK009 - Is the fallback source policy consistent between spec, plan and research (Crossref/DataCite, no funds added)? [Consistency, Spec §Preregistered queries, plan §Technical Context]
- [ ] CHK010 - Do base-rate counting rules (once per reason, irrelevant counted only in screened) match the contract? [Consistency, Assumptions, contracts/redteam-output.md]

## Acceptance Criteria Quality

- [ ] CHK011 - Are success criteria measurable (counts of queries, hits, verified entries, parse checks)? [Measurability, SC-001..SC-005]
- [ ] CHK012 - Is the quote-length limit (< 15 words) stated as a checkable criterion? [Measurability, SC-005]

## Edge Case Coverage

- [ ] CHK013 - Are fewer-than-15-hit queries, missing OA full text, duplicates and metadata conflicts addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the handling of known-item works recalled from prior knowledge specified so they leave a logged trail? [Edge Case, Assumptions, research.md]

## Non-Functional (security, privacy, provenance)

- [ ] CHK015 - Are key-handling (bearer header only, never logged) and forbidden-source rules stated? [Security, FR-009]
- [ ] CHK016 - Is the write set bounded explicitly, with git writes prohibited? [Constraint, FR-009]

## Notes

- Items are reviewer-owned; evaluate after implement.
