# Drum fill checklist: requirements quality

**Purpose**: Check that preview, the single bar and undo are fully and clearly required
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

- [x] CHK001 Is the fill bar defined exactly? [Clarity, Spec §FR-001, §Assumptions]
- [x] CHK002 Is it stated what must stay unchanged? [Completeness, Spec §FR-002, §FR-005]
- [x] CHK003 Is "preview" defined by an observable state? [Clarity, Spec §US1-1, §FR-003]
- [x] CHK004 Is undo defined before and after the change is kept? [Coverage, Spec §US1-3, §US1-4]
- [x] CHK005 Are the refusals listed, with nothing written? [Coverage, Spec §Edge Cases]
- [x] CHK006 Is the missing window route named, with acceptance text? [Scope, Spec §Out of scope]
- [x] CHK007 Can the success criteria be decided by a test? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK008 Is it stated that nothing is sent? [Privacy, Spec §Assumptions]

## Review 2026-12-21

Each item was read against spec.md after it was generated and before the analysis. CHK004 failed first: the spec covered
only discarding the preview; US1-4 and the end of FR-003 were added. CHK006 failed first: the window route was a
requirement (old FR-005) that this feature does not meet; it is now out of scope with a proposed feature. The other
items were met as written, CHK008 by the new last assumption.
