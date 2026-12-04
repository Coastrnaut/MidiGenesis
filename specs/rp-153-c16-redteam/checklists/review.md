# Requirements Review Checklist: RP-153 Red team C16

**Purpose**: Unit tests for the red-team requirements (blindness, preregistration, logging, screening, verification,
audit, output schema)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement's writing quality satisfied; it does not mean the
work is done. `/speckit-implement` reads checklist state but does not change markers.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated exactly (fields of C16.json and scope.md) so that any other read is identifiable as a breach? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section and FR-001; r2-supplement.md lists the R2 pass inputs)
- [x] CHK002 - Is a negation written for every reason R1..R4 and for the claim level? [Completeness, Spec §Negations] (Met: Negations N1-N4 plus claim level)
- [x] CHK003 - Does each reason have >= 8 preregistered queries including failure, null-result, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: 9 queries per reason with failure/null/limitation/survey/neutral terms; FR-002)
- [x] CHK004 - Are all required fields of an evidence entry listed? [Completeness, FR-005, Key Entities] (Met: FR-005 and Key Entities)
- [x] CHK005 - Are the Phase 2 audit inputs (C16.json, review files, argument node, counterarguments section) enumerated? [Completeness, FR-007] (Met: FR-007)

## Requirement Clarity

- [x] CHK006 - Is `direct` defined for this music claim (symbolic measurement only) with the treatment of audio and perception studies stated? [Clarity, Spec §Clarifications] (Met: Clarifications directness Q, reconciled with FR-005 and T014 (audio generation direct))
- [x] CHK007 - Are stance categories (opposes/supports/mixed/irrelevant) defined against the reason text? [Clarity, Spec §Clarifications] (Met: Clarifications stance Q)
- [x] CHK008 - Is "top hits" defined (source ranking, 20 Crossref + 10 DataCite per query)? [Clarity, Spec §Clarifications, Assumptions] (Met: Clarifications screening Q and Assumptions (source relevance ranking))

## Requirement Consistency

- [x] CHK009 - Is the fallback source policy consistent between spec, plan and research (Crossref/DataCite, no funds added)? [Consistency, Spec §Preregistered queries, plan §Technical Context] (Met: spec, plan Constraints and research.md agree; supplementary-round fallbacks now stated in spec FR-010 and plan)
- [x] CHK010 - Do base-rate counting rules (once per reason, irrelevant counted only in screened) match the contract? [Consistency, Assumptions, contracts/redteam-output.md] (Met: Assumptions match contract base_rate keys screened/opposes/supports/mixed)

## Acceptance Criteria Quality

- [x] CHK011 - Are success criteria measurable (counts of queries, hits, verified entries, parse checks)? [Measurability, SC-001..SC-005] (Met: SC-001..SC-005 are counts and parse checks)
- [x] CHK012 - Is the quote-length limit (< 15 words) stated as a checkable criterion? [Measurability, SC-005] (Met: SC-005)

## Edge Case Coverage

- [x] CHK013 - Are fewer-than-15-hit queries, missing OA full text, duplicates and metadata conflicts addressed? [Edge Case, Spec §Edge Cases] (Met: Edge Cases)
- [x] CHK014 - Is the handling of known-item works recalled from prior knowledge specified so they leave a logged trail? [Edge Case, Assumptions, research.md] (Met: Assumptions last bullet; research.md known-item lookups logged)

## Non-Functional (security, privacy, provenance)

- [x] CHK015 - Are key-handling (bearer header only, never logged) and forbidden-source rules stated? [Security, FR-009] (Met: FR-009)
- [x] CHK016 - Is the write set bounded explicitly, with git writes prohibited? [Constraint, FR-009] (Met: FR-009 and new FR-010 (supplementary round write set))

## Notes

- Items are reviewer-owned; evaluate after implement.
