# Estimate checklist: requirements quality

**Purpose**: Check that a guess is never shown as a fact
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is it defined when the estimate is made? [Clarity, Spec FR-001, FR-009]
- [X] CHK002 Are all places named where the mark is shown? [Completeness, Spec FR-005]
- [X] CHK003 Is it defined how a chord loses the mark? [Clarity, Spec FR-006, Clarifications]
- [X] CHK004 Is it stated what is never changed? [Consistency, Spec FR-004]
- [X] CHK005 Are thin or odd inputs covered? [Coverage, Spec Edge Cases]
- [X] CHK006 Is the result measurable? [Measurability, Spec SC-001]
- [X] CHK007 Are old songs protected? [Consistency, Spec SC-003]
- [X] CHK008 Is the limit of the claim stated? [Assumption, Spec Assumptions]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: per import, when asked, two places
- CHK002: Met: five; the exception is named in the contract
- CHK003: Met: setting the symbol
- CHK004: Met: given sections, given chords, notes
- CHK005: Met: empty bar, one pitch, drums, uniform music, very long
- CHK006: Met: 3 starts, 24 roots
- CHK007: Met: same content and fingerprint
- CHK008: Met: accuracy on real songs is not measured

## Second review 2026-12-13

All items unticked in thought and read again against the spec with its amendments, then the code and both tests.

- CHK001, CHK003 to CHK008: Met; the third place that offers the estimate is in amendment 002.
- CHK002: Met in words ("what the assistant reads"), not in the code: two texts for the AI had no mark, and a copied chord lost it.
  Corrected with amendment 004. The contract's line about `score.harmony` is replaced by amendment 001.
