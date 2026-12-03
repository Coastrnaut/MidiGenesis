# Review Checklist: RP-155 Red team C18 (requirements quality)

**Purpose**: Unit tests for the requirements of the C18 red-team review (blindness, preregistration, search logging,
verification, audit, output validity)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the work
is done. `/speckit-implement` reads this state but does not change markers.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated exactly (fields of lit/C18.json and scope.md) so that any other read before Phase 2 is identifiable as a breach? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation stated for every reason R1..R4 with the evidence type that would establish it? [Completeness, Spec §Negations]
- [ ] CHK003 - Does each reason have >= 8 preregistered queries covering failure, null-result, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are all output files and their schemas named (JSON, JSONL, CSV)? [Completeness, FR-003, FR-004, FR-008]
- [ ] CHK005 - Are the Phase 2 audit inputs enumerated (lit/C18.json, review files, argument node, counterarguments section)? [Completeness, FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "top hits" defined per source (Crossref 20, DataCite 15) so screening depth is unambiguous? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are stance labels (opposes/supports/mixed/irrelevant) defined against the reason text as worded, including for audio-only and playlist works? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is "direct" defined for the music reasons and for the R4 diversity-metric works? [Clarity, FR-005]
- [ ] CHK009 - Is the meaning of "detects duplication" for R4 stated so evidence on false positives/negatives can be classified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Are the source deviation rules consistent between spec, plan and research.md (OpenAlex deferred, Crossref + DataCite used)? [Consistency, FR-010]
- [ ] CHK011 - Do base-rate counting rules (once per reason; irrelevant counts only in screened) agree between Assumptions and the contract? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 - Is SC-003 (>= 2 verified opposing/mixed entries per reason, or explicit none-found statement) objectively checkable? [Measurability, SC-003]
- [ ] CHK013 - Is the quote limit (< 15 words) testable across all output files? [Measurability, SC-005]
- [ ] CHK014 - Are verdict values limited to a fixed set with required scope/text for narrow and concede? [Measurability, SC-004]

## Scenario & Edge Case Coverage

- [ ] CHK015 - Is behaviour defined for queries returning fewer than 15 hits? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is behaviour defined when a relevant work has no open-access full text? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the OpenAlex rerun after reset captured as a required follow-up? [Coverage, FR-010]
- [ ] CHK018 - Is handling of citation-chased works (outside the logged queries) defined so they do not distort base rates? [Coverage, Spec §Assumptions]

## Non-Functional (safety, privacy, provenance)

- [ ] CHK019 - Are key-handling rules (bearer header only, never logged) stated? [Security, FR-009]
- [ ] CHK020 - Is the write-set boundary stated (spec dir, three lit files, shared docs/pdf) with no git writes? [Constraint, FR-009]
- [ ] CHK021 - Is untrusted-download handling (never execute, python -I) covered? [Security, Gap]

## Notes

- Items are evaluated by the reviewer; the agent records its own assessment in the analyze step only.
