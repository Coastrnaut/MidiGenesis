# Research Iteration Requirements Quality Checklist: MG-290 Research iteration

**Purpose**: Reviewer-owned audit of the requirements for the research backlog, the inline-form fix and the before/after record
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirements-quality criterion satisfied; it does not mean
implementation is complete. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [ ] CHK001 - Does the spec enumerate every MG-286/MG-287 finding that must become a backlog item, so coverage can be counted? [Completeness, Spec §FR-005]
- [ ] CHK002 - Are all required backlog item fields listed with their allowed values (status, scope, priority)? [Completeness, Spec §FR-004, Clarifications]
- [ ] CHK003 - Are the before/after quantities to record (pairs, excluded, mean difference, r, p, Holm decision, failed cells, validity failures) specified explicitly? [Completeness, Spec §FR-008]
- [ ] CHK004 - Is the treatment of the off-limits chord-map defect (report with required module, no workaround) stated as a requirement rather than only an assumption? [Completeness, Spec §FR-009]
- [ ] CHK005 - Are requirements defined for which historical fixtures must remain unchanged and how an unavoidable change is versioned? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK006 - Is "counterevidence" defined precisely enough (competing explanation or contrary data) that an empty or trivial entry can be rejected? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the boundary between "inline form" and "template name" defined unambiguously (the `:` rule) and is its error behaviour specified? [Clarity, Spec §FR-001, US2]
- [ ] CHK008 - Are the P1/P2/P3 priority rules objective enough for two reviewers to assign the same priority? [Clarity, Clarifications]
- [ ] CHK009 - Is "reproducible" defined (pre-fix revision, regeneration commands, checker comparison) rather than asserted? [Clarity, Spec §FR-008, Clarifications]

## Requirement Consistency

- [ ] CHK010 - Is overwriting the committed MG-286 report consistent with preserving historical evidence (pre-fix revision recorded, MG-286 markdown updated, not silently replaced)? [Consistency, Clarifications]
- [ ] CHK011 - Are the iteration's tuning-set-only statements consistent with the frozen preregistration's confirmatory/exploratory split? [Consistency, Spec §FR-009]
- [ ] CHK012 - Do the success criteria (SC-002: 0 form-lookup failures) and edge cases (remaining failures counted) agree on how other failures are reported? [Consistency, Spec §SC-002, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001 (100% findings covered) be measured against a fixed finding list? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is the "before" check's behaviour when git history is unavailable specified so that it can never count as a pass? [Measurability, Clarifications]
- [ ] CHK015 - Are the five checker negative cases in SC-004 identified individually? [Measurability, Spec §SC-004, §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Is the scenario where the fix changes or reverses an earlier effect (e.g. A1 vs A0 on O3) required to be reported rather than dropped? [Coverage, Edge Cases]
- [ ] CHK017 - Are requirements stated for evidence references that become stale after the re-run (JSON pointer no longer resolving)? [Coverage, Edge Cases]
- [ ] CHK018 - Are malformed inline forms and unknown names covered with distinct error codes? [Edge Case, Spec §US2]

## Non-Functional, Offline and Provenance

- [ ] CHK019 - Is it required that no step reads the sealed holdout, uses human data or makes network calls (offline default; authorised networking not needed)? [Non-Functional, Spec §Assumptions]
- [ ] CHK020 - Are new sources required to be verified and recorded in the register with limitations and provenance/licence? [Provenance, Plan research.md]
- [ ] CHK021 - Is the Qt/network-free status of the core fix and its check stated as a constraint? [Dependency, Plan]
- [ ] CHK022 - Are lock invariants (track/chord/note locks) explicitly out of scope or shown unaffected by the form-resolver change? [Gap]
- [ ] CHK023 - Is the MIT licence/no-copied-material constraint applied to the backlog and report content? [Gap]

## Dependencies and Assumptions

- [ ] CHK024 - Is the assumption that template names never contain `:` validated by a requirement or test? [Assumption, research.md D1]
- [ ] CHK025 - Are the off-limits modules and the owner-run blockers named so the lead can schedule them? [Dependency, Clarifications]

## Notes

- Defaults (autonomous run): depth Standard; audience lead reviewer at merge; focus research-report integrity and regression/evidence coverage.
