# Review Checklist: RP-155 Red team C18 (requirements quality)

**Purpose**: Unit tests for the requirements of the C18 red-team review (blindness, preregistration, search logging,
verification, audit, output validity)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the work
is done. `/speckit-implement` reads this state but does not change markers.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated exactly (fields of lit/C18.json and scope.md) so that any other read before Phase 2 is identifiable as a breach? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section names exactly lit/C18.json claim_text, revised_claim, reason text/revised_text and scope.md; FR-001)
- [x] CHK002 - Is a negation stated for every reason R1..R4 with the evidence type that would establish it? [Completeness, Spec §Negations] (Met: Negations N1-N4 each state the negation and the evidence types that would establish it)
- [x] CHK003 - Does each reason have >= 8 preregistered queries covering failure, null-result, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: 9 queries per reason; new Clarification maps query types per reason and records the missing types as a preregistration limitation)
- [x] CHK004 - Are all output files and their schemas named (JSON, JSONL, CSV)? [Completeness, FR-003, FR-004, FR-008] (Met: FR-003 (JSONL fields), FR-004 (CSV header), FR-008 and contracts/redteam-output.md (JSON schema))
- [x] CHK005 - Are the Phase 2 audit inputs enumerated (lit/C18.json, review files, argument node, counterarguments section)? [Completeness, FR-007] (Met: FR-007 lists lit/C18.json, review-round2/3 files, argument-nodes/C18.md, counterarguments C18 section)

## Requirement Clarity

- [x] CHK006 - Is "top hits" defined per source (Crossref 20, DataCite 15) so screening depth is unambiguous? [Clarity, Spec §Clarifications] (Met: Clarifications: Crossref 20 (two pages of 10) plus DataCite 15 per query)
- [x] CHK007 - Are stance labels (opposes/supports/mixed/irrelevant) defined against the reason text as worded, including for audio-only and playlist works? [Clarity, Spec §Clarifications] (Met: New Clarification defines opposes/supports/mixed/irrelevant against the reason text; audio and playlist works covered)
- [x] CHK008 - Is "direct" defined for the music reasons and for the R4 diversity-metric works? [Clarity, FR-005] (Met: Clarifications and FR-005: direct = measured on real music collections or generation; generic NLP/vision diversity works direct=false)
- [x] CHK009 - Is the meaning of "detects duplication" for R4 stated so evidence on false positives/negatives can be classified? [Clarity, Spec §Clarifications] (Met: Clarifications define 'detects duplication' and what bears on it (false positives, false negatives under transformation, metric validity))

## Requirement Consistency

- [x] CHK010 - Are the source deviation rules consistent between spec, plan and research.md (OpenAlex deferred, Crossref + DataCite used)? [Consistency, FR-010] (Met: Spec preregistration, plan Summary/Dependencies and research.md deviation all say OpenAlex deferred, Crossref + DataCite used)
- [x] CHK011 - Do base-rate counting rules (once per reason; irrelevant counts only in screened) agree between Assumptions and the contract? [Consistency, Spec §Assumptions] (Met: Assumptions (once per reason; irrelevant only in screened) match the contract's base_rate keys and the delivered base_rate_note)

## Acceptance Criteria Quality

- [x] CHK012 - Is SC-003 (>= 2 verified opposing/mixed entries per reason, or explicit none-found statement) objectively checkable? [Measurability, SC-003] (Met: SC-003: count verified opposes/mixed entries with sha256 per reason, or an explicit none-found statement)
- [x] CHK013 - Is the quote limit (< 15 words) testable across all output files? [Measurability, SC-005] (Met: SC-005: whitespace word count of every quote field in the three files)
- [x] CHK014 - Are verdict values limited to a fixed set with required scope/text for narrow and concede? [Measurability, SC-004] (Met: New Clarification fixes the verdict set and what narrow and concede (and stands, drop) must carry)

## Scenario & Edge Case Coverage

- [x] CHK015 - Is behaviour defined for queries returning fewer than 15 hits? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: fewer than 15 hits, screen all and log the count; SC-002 now sums over a query's calls)
- [x] CHK016 - Is behaviour defined when a relevant work has no open-access full text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: no OA PDF means listed in screening but not verified evidence)
- [x] CHK017 - Is the OpenAlex rerun after reset captured as a required follow-up? [Coverage, FR-010] (Met: FR-010 requires an open tasks.md rerun task (T016 open))
- [x] CHK018 - Is handling of citation-chased works (outside the logged queries) defined so they do not distort base rates? [Coverage, Spec §Assumptions] (Met: Assumptions: citation-chased works may be included, marked, not counted in the base rate)

## Non-Functional (safety, privacy, provenance)

- [x] CHK019 - Are key-handling rules (bearer header only, never logged) stated? [Security, FR-009] (Met: FR-009: key only as bearer header, never printed, logged or written)
- [x] CHK020 - Is the write-set boundary stated (spec dir, three lit files, shared docs/pdf) with no git writes? [Constraint, FR-009] (Met: FR-009: spec dir, three redteam lit files, docs/pdf; no git writes)
- [x] CHK021 - Is untrusted-download handling (never execute, python -I) covered? [Security, Gap] (Met: FR-009 and plan Constraints now cover untrusted downloads (hash and read only, python -I, never executed))

## Notes

- Items are evaluated by the reviewer; the agent records its own assessment in the analyze step only.
