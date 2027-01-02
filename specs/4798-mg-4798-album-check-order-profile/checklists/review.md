# Review Checklist: MG-4798

**Purpose**: Requirements quality (ownership of files and folders, refusal before writing, byte-identity, test and plant per acceptance point)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: These items are reviewer-owned. `[x]` means the outside judge found the requirement well written; it does not
mean the work is done. `/speckit-implement` reads this file but never changes its markers.

## Clarity of the choice

- [x] CHK001 - Is 'the person chose an order' defined by stored fields only, including the case of an explicit `arc_template: "classic"`? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the relation of `not_counted` and `not_applicable` defined for a rule that could not run? [Consistency, Spec §Edge Cases, Clarifications]

## Unchanged outputs

- [x] CHK003 - Is it stated that export bundles, `album arc` and stored albums stay byte-identical? [Measurability, Spec §FR-004, SC-002]
- [x] CHK004 - Is it stated which commands change (both `album check` commands) and which do not? [Completeness, Spec §Background, FR-002]

## Counting

- [x] CHK005 - Are the rules that keep counting without a chosen order (tempo band, key set, palette) named? [Completeness, Spec §US1, FR-003]
- [x] CHK006 - Is the new outcome word listed as a visible change for readers of the JSON? [Assumption, Spec §Assumptions, contracts/check-outcome.md]

## Tests and plants

- [x] CHK007 - Does each acceptance scenario (AS1-AS5) map to a test, and is a plant required that counts order rules without a choice? [Traceability, Spec §FR-006]

## Notes

- Left unchecked for the outside judge (builder rules 2026-12-25).
