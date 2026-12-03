# Evidence Requirements Quality Checklist: Evidence C16-R1 (RP-098)

**Purpose**: Unit tests for the requirements of the C16-R1 evidence task (verification, merge rules, argument note,
counterevidence, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are all three verification checks (identity, cached-PDF hash, locator read) required before the BEAT merge? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the set of candidate fields to preserve on merge specified, including `revision`, `merged_from` and `music_domain`? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK003 - Is the logging requirement for a dropped candidate (file, reason) specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Are the argument note's required contents (joint entailment, strongest counterevidence, concession) specified? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the requirement to keep the reviewer's FIGARO wording and the "all learned models" scope stated? [Completeness, Spec §US2]

## Requirement Clarity
- [ ] CHK006 - Is the rule for choosing between the arXiv preprint and the ICML/PMLR record unambiguous? [Clarity, Spec §FR-012]
- [ ] CHK007 - Is "strongest counterevidence" for C16-R1 named concretely enough that two reviewers pick the same item? [Clarity, Spec §US2]
- [ ] CHK008 - Is it clear that groove-consistency fidelity must not be presented as a quality judgement? [Clarity, Spec §US2 scenario 1]
- [ ] CHK009 - Is the "awaiting re-review" status expressed so the integration step can detect merged items? [Clarity, Spec §FR-009]

## Requirement Consistency
- [ ] CHK010 - Is the baseline consistent across ledger (2/2), matrix (3/3) and spec, or is the difference explained? [Conflict, Spec §Clarifications]
- [ ] CHK011 - Is the PDF cache location (`docs/pdf/`) consistent with the umbrella and ledger `out/paper-cache` wording, or is the difference explained? [Consistency, Spec §Clarifications]
- [ ] CHK012 - Are the permitted write targets consistent across FR-008, FR-013, plan and quickstart? [Consistency]

## Acceptance Criteria Quality
- [ ] CHK013 - Can SC-003 ("100% of works named in the note are counted or merged") be judged objectively? [Measurability, Spec §SC-003]
- [ ] CHK014 - Is the closure report format ("counted 3 + merged pending M") defined well enough to be checked? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage
- [ ] CHK015 - Are requirements defined for a hash mismatch (re-fetch vs drop, both hashes logged)? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Are requirements defined for locator numbers that differ from the scout finding? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the concurrent-edit risk on `lit/C16.json` addressed (wait for "proceed", re-read)? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions
- [ ] CHK018 - Is the assumption that no new search is needed justified against the acceptance text ("if any exists")? [Assumption, Spec §Assumptions]
- [ ] CHK019 - Is the dependency on the lead's independent re-review for counting stated? [Dependency, Spec §FR-009]

## Notes
- Items are left unchecked for the independent reviewer.
