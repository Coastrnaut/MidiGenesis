# Evidence Checklist: MG-2085

**Purpose**: are the requirements written so that the named proof can decide them? An independent reader ticks the boxes.
**Created**: 2027-01-02
**Feature**: [spec.md](../spec.md)

- [ ] CHK001 Does the spec require the exit code and the printed refusal from the same call? [Completeness, Spec FR-001, FR-002]
- [ ] CHK002 Is "refuses an evidence entry" defined narrowly enough for the named tests to cover it? [Clarity, Spec Assumptions]
- [ ] CHK003 Is an allowed entry required to end with 0, so that a program that always fails would not pass? [Measurability, Spec FR-003]
- [ ] CHK004 Is it stated what the tests do not cover (plain text form, paid entries in the real program)? [Coverage, Plan table]
- [ ] CHK005 Is it clear what belongs to MG-2084 and MG-3810? [Consistency, Spec Assumptions]
