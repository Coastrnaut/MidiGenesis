# Verdict Checklist: NE5' judges a real MG-1134 records folder rightly

**Purpose**: Unit tests for the requirements: no true folder fails, no false folder passes, the checker stays independent
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader who didn't write the spec judged the requirement to be well written. It doesn't mean that the code is done. The writer judges nothing.

Ticks from the outside reader's report of ba5bce2527, 2026-12-30: C:/GIT/MidiGenesis-tmp/closeout/reads-5365.md (sha256 35ab59b3a177aeb5…). CHK005 and CHK013 were "not met" (F1); the texts are
mended in ed9033f95e, and the reader's second look there says "met" for both (the same report, now sha256 92fe1cfdd9a0e38b…).

## No false failure

- [x] CHK001 Is each of the three gaps of the ledger entry covered by a requirement and a scenario? [Completeness, Spec §FR-001, §FR-004, §FR-005]
- [x] CHK002 Are the two added gaps (tool copies, windows over the same bars) shown to belong to AC-1? [Traceability, Spec §Background, §FR-003, §FR-007]
- [x] CHK003 Is every form of answer text defined that MG-1134 can keep: bare, fenced, with text around it, with a stand-in track name, without a track? [Coverage, Spec §Edge Cases, §Clarifications]
- [x] CHK004 Is it said which neighbours take part in the overlap rule, and why? [Clarity, Spec §FR-005, research.md R7]
- [x] CHK005 Is it stated which differences between the two contracts are left, and that they can't cause a false verdict unnoticed? [Boundary, Spec §Assumptions, §Out of Scope]

## No false pass

- [x] CHK006 Is it specified what happens to every part of an answer that can't be rebuilt? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK007 Are the proofs for a check-built answer listed one by one, with the limit that stays? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK008 Is the use of the window's track for an unknown track name justified, and is it said what still catches a wrong note? [Assumption, Spec §Clarifications]
- [x] CHK009 Is it excluded that the sidecar steers the rebuild? [Consistency, Spec §Clarifications]
- [x] CHK010 Does each planted fault have an expected cause and failure, not only a "fails"? [Measurability, contracts/role-result-folder.md, §SC-002]

## The fixed rule

- [x] CHK011 Is the reading of rule section 4(2) shown as a reading, with who confirms it and what happens if the answer is no? [Assumption, Spec §Assumptions]
- [x] CHK012 Is the origin of a shortened note consistent with rule section 2 and with MG-1134? [Consistency, Spec §FR-006, research.md R8]
- [x] CHK013 Are the points that MG-1038's text leaves open named with the value chosen? [Ambiguity, Spec §Assumptions]
- [x] CHK014 Is it measurable that the planted cases and pinned files stay the same? [Measurability, Spec §FR-008, §SC-003]

## Independence

- [x] CHK015 Is it stated what the author has read of the product, and who works the expected values out again? [Completeness, Spec §FR-009, §Clarifications]
- [x] CHK016 Is it clear that nothing here is a statement about a real folder? [Honesty, Spec §Assumptions]
