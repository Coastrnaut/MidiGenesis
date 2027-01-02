# Evidence Checklist: MG-4981

**Purpose**: are the requirements written so that the named proof can decide them? An independent reader ticks the boxes.
**Created**: 2027-01-02
**Feature**: [spec.md](../spec.md)

- [ ] CHK001 Is "a kill at that point" defined, now that the point lies inside one store step? [Clarity, Spec Assumptions]
- [ ] CHK002 Is it said plainly what has not run yet, and that a power cut is not claimed? [Consistency, Spec Assumptions, Plan]
- [ ] CHK003 Are all store steps of a correction covered, not only the last? [Coverage, Spec SC-001]
- [ ] CHK004 Is a candidate that lost its link before the repair covered? [Completeness, Spec FR-003]
- [ ] CHK005 Is the song on disk, opened again after the kill, part of the measure? [Measurability, Spec SC-003]
- [ ] CHK006 Is it clear what MG-5278 built and what this feature adds? [Consistency, Spec Assumptions]
