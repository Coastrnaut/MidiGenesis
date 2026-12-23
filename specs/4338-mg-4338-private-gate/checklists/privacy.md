# Privacy Checklist: No AI request with a marked song (MG-4338)

**Purpose**: Judge whether the written requirements keep marked music away from every AI
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who didn't write the specification judges each box. `[x]` means the requirement is written well enough, not that anything is built.

- [ ] CHK001 Is every route R1 to R11 of the shared list named, with the expected end state in stage 1? [Completeness, Spec §FR-004]
- [ ] CHK002 Is it stated what happens to a request that says nothing about its content, with no exception? [Clarity, Spec §FR-003]
- [ ] CHK003 Is it clear whose marks count when another song is open at the send? [Clarity, Spec §FR-001, US2]
- [ ] CHK004 Are requirements given for saved, waiting, repeated and retried requests? [Coverage, Spec §FR-006]
- [ ] CHK005 Is the order of private check, consent, cost and network stated without doubt? [Consistency, Spec §FR-004]
- [ ] CHK006 Is "nothing was sent" defined so that it can be measured? [Measurability, Spec §FR-005]
- [ ] CHK007 Is it stated that models on this computer count as an AI? [Clarity, Clarifications]
- [ ] CHK008 Is the case of a song that was closed or can't be found covered? [Edge Case]
- [ ] CHK009 Is the limit of a request that has already started written down? [Assumption]
