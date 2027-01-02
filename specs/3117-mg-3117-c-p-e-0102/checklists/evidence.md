# Evidence Checklist: MG-3117

**Purpose**: are the requirements written so that the named proof can decide them? An independent reader ticks the boxes.
**Created**: 2027-01-02
**Feature**: [spec.md](../spec.md)

- [ ] CHK001 Is "timeout 10" explained beside the documented 30 seconds? [Clarity, Spec Assumptions]
- [ ] CHK002 Is it required that the connection is still open when the program ends? [Completeness, Spec Scenario 2]
- [ ] CHK003 Are lower and upper limits of the time given? [Measurability, Spec SC-001]
- [ ] CHK004 Is the state of the song after an outside stop required? [Coverage, Spec FR-004]
- [ ] CHK005 Is it decided whether the planted run is needed for acceptance? [Ambiguity, Spec Clarifications]
- [ ] CHK006 Is the whole request on an open connection required to have no effect? [Coverage, Spec FR-002]
