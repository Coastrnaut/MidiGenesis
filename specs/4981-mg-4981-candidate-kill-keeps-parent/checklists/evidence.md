# Evidence Checklist: MG-4981

**Purpose**: are the requirements written so that the named proof can decide them? An independent reader ticks the boxes.
**Created**: 2027-01-02
**Feature**: [spec.md](../spec.md)

- [ ] CHK001 Is the reading of "a kill at that point" stated, now that the point no longer exists, and is it acceptable? [Clarity, Spec Assumptions]
- [ ] CHK002 Is it said plainly that no program was killed and no planted fault was run? [Consistency, Spec Assumptions, Plan]
- [ ] CHK003 Are all store steps of a correction covered, not only the last? [Coverage, Spec SC-001]
- [ ] CHK004 Is a candidate that lost its link before the repair covered? [Completeness, Spec FR-003]
- [ ] CHK005 Is it stated what the store on disk must guarantee and that this is not proved here? [Dependency, Spec Assumptions]
- [ ] CHK006 Is it clear that MG-5278 did the work? [Consistency, Spec Assumptions]
