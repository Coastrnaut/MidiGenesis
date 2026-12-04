# Evidence Requirements Quality Checklist: Evidence C01-R1 (RP-038)

**Purpose**: Unit tests for the requirements of the C01-R1 evidence task (verification, merge rules, argument note,
counterevidence, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are all three verification checks (identity, cached-PDF hash, locator read) required before any merge? [Completeness, Spec §FR-002] (met: FR-002 and FR-011 require identity, sha256 and locator read before merge)
- [x] CHK002 - Is the set of candidate fields that must be preserved on merge specified, including the added `revision` and `merged_from`? [Completeness, Spec §FR-003, data-model.md] (met: FR-003 keep all fields; data-model.md lists them plus revision and merged_from)
- [x] CHK003 - Is the logging requirement for a dropped candidate (where, which reason) specified? [Completeness, Spec §FR-005] (met: FR-005 names lit/screening-C01.csv and the drop reason)
- [x] CHK004 - Are requirements defined for what the argument note must contain (joint entailment, strongest counterevidence, answer or concession)? [Completeness, Spec §FR-006] (met: FR-006 joint entailment, counted-only citations, strongest counterevidence conceded or answered)

## Requirement Clarity
- [x] CHK005 - Is "strongest counterevidence" for C01-R1 defined so two reviewers would pick the same item (NotaGen vs Text2midi)? [Clarity, research.md D4] (met: research.md D4 fixes the strongest counterevidence as the end-to-end models Text2midi plus NotaGen)
- [x] CHK006 - Is it unambiguous whether NotaGen goes to `links` or `contrary`? [Clarity, Spec §Clarifications] (met: Clarification 1 and research.md D1: contrary)
- [x] CHK007 - Is the scope of the rebuttal ("general-purpose LLMs", "fine-grained checkable attributes") stated precisely enough to be checked against the sources? [Clarity, research.md D4] (met: research.md D4 and US2 scenario 1 state the scope (general-purpose LLMs, fine-grained checkable attributes))
- [x] CHK008 - Is "unreviewed" status expressed in a way the integration step can detect? [Clarity, Spec §Clarifications] (met: Clarification 2: revision 3, merged_from, no reviewer fields)

## Requirement Consistency
- [x] CHK009 - Is the 4-sentence note limit consistent with the umbrella spec's argument-note rule? [Consistency, Spec §FR-006] (met: Context inherits the umbrella 4-sentence rule; FR-006 matches)
- [x] CHK010 - Are the permitted write targets consistent across spec FR-008, plan and quickstart? [Consistency] (met: FR-008, plan Storage and quickstart step 5 name the same three lit files (PDF read only))
- [x] CHK011 - Is the PDF cache location (`docs/pdf/`) consistent with the umbrella's `out/paper-cache` wording, or is the difference explained? [Conflict, Gap] (met: Clarification (lead decision): docs/pdf/ primary, out/paper-cache legacy fallback)

## Acceptance Criteria Quality
- [x] CHK012 - Can SC-003 ("100% of works named in the note are counted or merged") be judged objectively? [Measurability, Spec §SC-003] (met: SC-003 is a count of named works against the C01-R1 link and contrary lists (quickstart step 3))
- [x] CHK013 - Is the end state "implemented, awaiting re-review" defined as the acceptance outcome rather than "done"? [Acceptance Criteria, Spec §FR-009] (met: FR-009)

## Scenario & Edge Case Coverage
- [x] CHK014 - Are requirements defined for a hash mismatch, an unreadable locator and an inaccurate paraphrase? [Edge Case, Spec §Edge Cases] (met: Edge Cases cover hash mismatch, locator not supporting the paraphrase (correct or drop))
- [x] CHK015 - Is the concurrent-edit risk on `lit/C01.json` (another agent) addressed with a re-read-before-write requirement? [Coverage, Spec §Edge Cases] (met: Edge Cases and Assumptions: wait for proceed, re-read before writing)
- [x] CHK016 - Is it specified what happens if verification drops an existing counted link (count falls below 3)? [Gap, Spec §Clarifications] (met: Clarification added 2026-12-03 (checklist review): log, targeted search, else report below target)

## Non-Functional / Constraints
- [x] CHK017 - Are access constraints (open access only, OpenAlex key as header only, quotes < 15 words) specified? [Non-Functional, Spec §FR-010, plan.md] (met: FR-010 and plan Primary Dependencies (key as bearer header, never printed))
- [x] CHK018 - Is the prohibition on git writes and on `.specify/feature.json` edits stated? [Constraint, Spec §FR-008] (met: FR-008)

## Notes
- Items are left unchecked for the reviewer.
