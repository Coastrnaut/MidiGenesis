# Review Checklist: MG-4782

**Purpose**: Requirements quality (ownership of files and folders, refusal before writing, byte-identity, test and plant per acceptance point)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: These items are reviewer-owned. `[x]` means the outside judge found the requirement well written; it does not
mean the work is done. `/speckit-implement` reads this file but never changes its markers.

## Ownership

- [ ] CHK001 - Is it stated that `manifest.json` is never replaced without `--overwrite`, for every kind of entry with that name? [Completeness, Spec §FR-001, Edge Cases]

## Refusal before writing

- [ ] CHK002 - Is the refusal required before any dev file is written, dry runs included? [Clarity, Spec §FR-001, US1 AS3]
- [ ] CHK003 - Is the message defined when both the dev folder and the manifest would be refused? [Consistency, Spec §Clarifications]

## Byte-identity

- [ ] CHK004 - Are the outputs with `--overwrite` and without a manifest required to be byte-identical to today? [Measurability, Spec §FR-002, SC-002]

## Tests and plants

- [ ] CHK005 - Does each acceptance scenario map to a test case, and is a plant required that removes the check? [Traceability, Spec §FR-004]
- [ ] CHK006 - Is the change of the `--overwrite` description stated as visible wording for the owner? [Completeness, Spec §FR-003, Assumptions]

## Notes

- Left unchecked for the outside judge (builder rules 2026-12-25).
