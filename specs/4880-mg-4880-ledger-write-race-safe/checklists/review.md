# Review Checklist: MG-4880

**Purpose**: Requirements quality (ownership of files and folders, refusal before writing, byte-identity, test and plant per acceptance point)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: These items are reviewer-owned. `[x]` means the outside judge found the requirement well written; it does not
mean the work is done. `/speckit-implement` reads this file but never changes its markers.

## Ownership

- [ ] CHK001 - Is it stated that a save never replaces a file that got the ledger's name after the hash check? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it defined what stays under the ledger's name after every kind of refusal, and which files are named? [Clarity, Spec §FR-002, FR-003, US1 AS4]
- [ ] CHK003 - Is the fate of this run's own new ledger on a refusal stated? [Completeness, Spec §Clarifications]

## Refusal before writing

- [ ] CHK004 - Is the behaviour after a stopped save (a set-aside file left) defined for the next save, without automatic repair? [Coverage, Spec §FR-005, Edge Cases]
- [ ] CHK005 - Is the limit on Linux and macOS (a writer that keeps the file open and writes in place) stated? [Assumption, Spec §Assumptions]

## Byte-identity

- [ ] CHK006 - Is it measurable that a save without another writer is byte-identical to today and leaves no extra file? [Measurability, Spec §FR-004, SC-002]

## Tests and plants

- [ ] CHK007 - Is it required that tests use only a test copy and never the real ledger? [Coverage, Spec §FR-006, Assumptions]
- [ ] CHK008 - Does each acceptance scenario name a test case and a plant that restores today's order? [Traceability, Spec §FR-006]

## Notes

- Left unchecked for the outside judge (builder rules 2026-12-25).
