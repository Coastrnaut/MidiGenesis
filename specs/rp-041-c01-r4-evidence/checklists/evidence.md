# Evidence Requirements Quality Checklist: Evidence C01-R4 (RP-041)

**Purpose**: Unit tests for the requirements of the C01-R4 evidence task (DataCite identity, version read, extra-link
rule, note concession)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are identity routes specified for both a DataCite DOI (Composer's Assistant) and a Crossref DOI (MusIAC)? [Completeness, Spec §FR-010, §Clarifications] (met: FR-010, Clarification 1 and research.md D1 (OpenAlex + doi.org for the Zenodo DOI); plan names Crossref for the MusIAC DOI)
- [x] CHK002 - Is the requirement to state the version actually read (arXiv vs proceedings) present for every merged item? [Completeness, Spec §FR-010] (met: FR-010 requires the version read in each merged item's limitations)
- [x] CHK003 - Are the concessions the note must keep (preservation by construction; below-original ratings; expert criticism) enumerated? [Completeness, Spec §FR-005, §Clarifications] (met: FR-005, US2 and Clarification 4 enumerate preservation by construction/unmeasured, below-original ratings, expert criticism)

## Requirement Clarity
- [x] CHK004 - Is "direct" for infilling studies defined by a concrete test (selected span regenerated in symbolic music with the rest as fixed context)? [Clarity, research.md D3] (met: research.md D3: selected span regenerated in symbolic multi-track music with the rest as fixed context)
- [x] CHK005 - Is the rule for which links the note names (direct first, at most one indirect origin link) stated precisely? [Clarity, Spec §Clarifications] (met: Clarification 3 (direct first, at most one indirect origin link); D4 S1 draft now marked superseded)
- [x] CHK006 - Is "preferred published version" reconciled with "version read = arXiv" without ambiguity in the record fields? [Ambiguity, Spec §Edge Cases] (met: Edge Cases reworded: published DOI is identity, version field records the version read)

## Requirement Consistency
- [x] CHK007 - Is a 5th/6th link consistent with the umbrella extra-link rule (direct study or different method)? [Consistency, plan.md Complexity Tracking] (met: plan Complexity Tracking and Context: extra links allowed because both are direct studies)
- [x] CHK008 - Is the working baseline (matrix 4/1 vs ledger 3/0) stated consistently across spec and plan? [Consistency, Spec §Assumptions] (met: Assumptions (matrix 4/1 working, ledger 3/0 stale); plan Scale says 4 counted links unchanged)
- [x] CHK009 - Is the umbrella's "identity via Crossref/DataCite/arXiv" consistent with the brief's "OpenAlex/Crossref" wording for this task? [Consistency, Spec §Clarifications] (met: Clarification 1 explains DataCite under umbrella FR-003; US1 scenario 1 aligned to OpenAlex/doi.org)

## Acceptance Criteria Quality
- [x] CHK010 - Can SC-002 ("direct links rise up to 3") be judged when only one candidate passes? [Measurability, Spec §SC-002] (met: SC-002 reworded: 1 plus the number of verified candidates, exclude rows for the rest)
- [x] CHK011 - Is "implemented, awaiting re-review" the defined end state? [Acceptance Criteria, Spec §FR-008] (met: FR-008)

## Scenario & Edge Case Coverage
- [x] CHK012 - Are requirements defined for one candidate passing and the other failing? [Coverage, Spec §US1] (met: FR-003 now states independent decisions per candidate)
- [x] CHK013 - Is the case where the arXiv and proceedings tables differ addressed? [Edge Case, Gap] (met: Edge Case added for differing arXiv vs proceedings tables)
- [x] CHK014 - Are concurrent edits of `lit/C01.json` addressed? [Coverage, Spec §Edge Cases] (met: Edge Cases: implement after proceed, re-read first)

## Non-Functional / Constraints
- [x] CHK015 - Are paywall constraints (LNCS not fetched) and quote limits stated? [Non-Functional, Spec §FR-009, plan.md] (met: FR-009 now states no LNCS fetch, no paywall bypass, quotes < 15 words; plan Constraints)
- [x] CHK016 - Is the unmeasured-preservation gap kept as a stated assumption rather than silently dropped? [Assumption, Spec §Assumptions] (met: Assumptions keep the unmeasured-preservation gap as conceded)

## Notes
- Items are left unchecked for the reviewer.
