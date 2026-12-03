# Research Register Requirements Checklist: MG-613 Song craft research register

**Purpose**: Reviewer-owned audit of the requirements quality for the Round 5 research register and traceability
matrix (completeness, clarity, consistency, measurability, coverage).
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement criterion satisfied; it does not mean the work is
done. Generated items are left unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 - Is the full set of Round 5 IDs that must have a matrix row stated explicitly (MG-612..MG-643, 32 rows)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all six cells of a traceability row (feature, decision, evidence, claim, limit, test) required, with "non-empty" defined? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK003 - Are the lab documents to be indexed enumerated, including both song trials, both pilots, the parameter sweep, the MCP trial and the prompt kit? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the register fields required for each new source listed (title, author/org, date, URL, exact section, paraphrase, method, limits, hypothesis, alternatives, test, feature IDs)? [Completeness, Spec §FR-004]
- [x] CHK005 - Is a requirement defined for listing fetched-but-unused or unreadable candidates as excluded with a reason? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is "lab measurement" defined precisely enough to decide whether a cited path qualifies (which roots, files vs directories)? [Clarity, Spec Clarifications]
- [x] CHK007 - Is "verified by a read-only fetch" defined with what must be recorded (date, page, exact section)? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "fabricated listening or user research" defined by an explicit phrase set rather than judgement? [Clarity, Spec Clarifications]
- [x] CHK009 - Is the rule for details visible in the lab review but absent from the fetched page (omit and say so) unambiguous? [Clarity, Spec §US2 scenario 2]

## Requirement Consistency

- [x] CHK010 - Is the treatment of pre-Round-5 sources (cite without editing their `informs`) consistent with the feature-map consistency rule of the register checker? [Consistency, Spec Clarifications, §FR-005]
- [x] CHK011 - Are the source-range rule (S1100..S1149 only) and the reuse rule for older IDs stated without conflict? [Consistency, Spec §FR-004, Edge Cases]
- [x] CHK012 - Is the minimal `research_check.py` change consistent with MG-612's concurrent ownership of round scoping (divergence note present)? [Consistency, Dependency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK013 - Are the numeric thresholds (32/32 rows, at least 20 new sources, at least 10 lab documents, at least 3 limit bullets, at least 10 self-test mutations) stated and objectively checkable? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Does each success criterion map to a named checker rule or test? [Traceability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are failure requirements defined for a stale lab path, an unregistered source ID, a duplicate row and an empty limit? [Coverage, Spec Edge Cases]
- [x] CHK016 - Is the case of a feature with no external literature (bootstrap, build cache, reconciliation) addressed with an acceptable evidence kind? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Is the case of an MG-642 decision that depends on an owner spend cap addressed without implying an approval? [Coverage, Gap]

## Non-Functional Requirements

- [x] CHK018 - Is the no-network requirement for the checker stated, and is the one-time research fetching separated from it? [Non-Functional, Spec §NFR-001]
- [x] CHK019 - Are privacy and hygiene requirements (no user-profile paths, no key-shaped strings, no copied text beyond a short quotation) specified? [Non-Functional, Spec §NFR-003, Edge Cases]
- [x] CHK020 - Is it explicit that docs/lab, the ledger and CLAUDE.md are not modified by this feature? [Non-Functional, Spec §NFR-002]

## Dependencies and Assumptions

- [x] CHK021 - Is the assumption that lab numbers are quoted as recorded (not re-measured) documented with its risk? [Assumption, Spec Assumptions]
- [x] CHK022 - Is the owner listening recorded in the lab (1 of 3 decisive pairs) framed as the lab's record rather than this feature's evidence? [Assumption, Spec Assumptions]
- [x] CHK023 - Is prior regression coverage (existing `governance.*`/`docs.*` suite and `research_check.py` outputs unchanged) required? [Coverage, Gap]

## Notes

- Items are for the lead's review; the implementing agent leaves them unchecked.
