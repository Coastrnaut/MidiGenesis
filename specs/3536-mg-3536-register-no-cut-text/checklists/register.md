# Register Requirements Quality Checklist: MG-3536

**Purpose**: Check that the requirements for a whole, stable, report-only register are complete, clear and measurable
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all three kinds of text that were cut (title, finding, verdict) named in the requirements? [Completeness, Spec §FR-001]
- [x] CHK002 Is the header wording required verbatim ("report only, never counted")? [Completeness, Spec §FR-002]
- [x] CHK003 Does the data model describe where finding texts appear, as well as titles and verdicts? [Completeness, data-model.md]
- [x] CHK004 Is the requirement that counted outputs stay unchanged stated, with the files it covers named? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "not cut" defined by a source comparison rather than a length? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the allowed folding in the Markdown (line breaks to spaces, `|` to `/`) stated, and is the JSON required to keep the original? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is "two runs" tied to the same inputs and to both files? [Clarity, Spec §FR-003]

## Consistency

- [x] CHK008 Do the ledger's counts (98 verdicts, 189 titles) and the measured counts (163 titles, 0 verdicts) have a stated reconciliation? [Consistency, Spec §Assumptions]
- [x] CHK009 Is the ownership rule (research files stay on research/paper) consistent between FR-005, the plan and the recording rule FR-007? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable without reading the generator's code? [Measurability, Spec §Success Criteria]

## Scenario and Edge Coverage

- [x] CHK011 Are the no-title and no-verdict cases specified? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK012 Are the verification revision, the delivering commit and the offline, no-spend, no-write conditions stated? [Assumption, Spec §FR-006, §Assumptions]

## Notes

- Review 2026-12-18: CHK003 failed at first (the data model named titles and verdicts only); data-model.md now says
  findings appear whole in the "Findings without an answer type" list (none on the current inputs). All 12 met.
