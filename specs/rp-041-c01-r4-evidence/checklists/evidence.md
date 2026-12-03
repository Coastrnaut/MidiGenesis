# Evidence Requirements Quality Checklist: Evidence C01-R4 (RP-041)

**Purpose**: Unit tests for the requirements of the C01-R4 evidence task (DataCite identity, version read, extra-link
rule, note concession)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are identity routes specified for both a DataCite DOI (Composer's Assistant) and a Crossref DOI (MusIAC)? [Completeness, Spec §FR-010, §Clarifications]
- [ ] CHK002 - Is the requirement to state the version actually read (arXiv vs proceedings) present for every merged item? [Completeness, Spec §FR-010]
- [ ] CHK003 - Are the concessions the note must keep (preservation by construction; below-original ratings; expert criticism) enumerated? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity
- [ ] CHK004 - Is "direct" for infilling studies defined by a concrete test (selected span regenerated in symbolic music with the rest as fixed context)? [Clarity, research.md D3]
- [ ] CHK005 - Is the rule for which links the note names (direct first, at most one indirect origin link) stated precisely? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "preferred published version" reconciled with "version read = arXiv" without ambiguity in the record fields? [Ambiguity, Spec §Edge Cases]

## Requirement Consistency
- [ ] CHK007 - Is a 5th/6th link consistent with the umbrella extra-link rule (direct study or different method)? [Consistency, plan.md Complexity Tracking]
- [ ] CHK008 - Is the working baseline (matrix 4/1 vs ledger 3/0) stated consistently across spec and plan? [Consistency, Spec §Assumptions]
- [ ] CHK009 - Is the umbrella's "identity via Crossref/DataCite/arXiv" consistent with the brief's "OpenAlex/Crossref" wording for this task? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality
- [ ] CHK010 - Can SC-002 ("direct links rise up to 3") be judged when only one candidate passes? [Measurability, Spec §SC-002]
- [ ] CHK011 - Is "implemented, awaiting re-review" the defined end state? [Acceptance Criteria, Spec §FR-008]

## Scenario & Edge Case Coverage
- [ ] CHK012 - Are requirements defined for one candidate passing and the other failing? [Coverage, Spec §US1]
- [ ] CHK013 - Is the case where the arXiv and proceedings tables differ addressed? [Edge Case, Gap]
- [ ] CHK014 - Are concurrent edits of `lit/C01.json` addressed? [Coverage, Spec §Edge Cases]

## Non-Functional / Constraints
- [ ] CHK015 - Are paywall constraints (LNCS not fetched) and quote limits stated? [Non-Functional, Spec §FR-009, plan.md]
- [ ] CHK016 - Is the unmeasured-preservation gap kept as a stated assumption rather than silently dropped? [Assumption, Spec §Assumptions]

## Notes
- Items are left unchecked for the reviewer.
