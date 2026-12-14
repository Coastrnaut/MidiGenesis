# Project Requirements Checklist: Studio project from an MG Chart

**Purpose**: Unit tests for the requirements of chart versions, placement edits and the AI-notes protection
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the requirement text was judged satisfactory; it does not mean the code is done.
Reviewed by the feature agent on 2026-12-14 before analyze.

## Chart version

- [x] CHK001 Are the stored items of a chart version (score, exact text, hash, dialect, rules name, writer) listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is per-note provenance defined, including derived notes? [Clarity, Spec §FR-002]
- [x] CHK003 Is the failure of a non-building import defined (nothing stored, code returned)? [Edge Case, Spec §FR-003]
- [x] CHK004 Is "durable" tied to the existing workspace service rather than a new store? [Consistency, Spec §Assumptions, §FR-001]

## Placement edits

- [x] CHK005 Is the edited region of the text exactly bounded for the option edit? [Clarity, Spec §FR-004]
- [x] CHK006 Is the private copy's position, name rule and the single renamed word defined? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK007 Is "music unchanged" stated for the private copy and "only that placement changes" for the option edit? [Measurability, Spec §US2, SC-002]
- [x] CHK008 Are unknown placement, bad option value and missing text cases covered with codes? [Edge Case, Spec Edge Cases]
- [x] CHK009 Is saving an edit tied to the service's normal checks (locks, stale base)? [Consistency, Spec §FR-006]
- [x] CHK010 Are reopen, re-export and undo outcomes stated measurably (hash, bytes)? [Measurability, Spec §FR-007, §FR-008, SC-004]

## AI-notes protection

- [x] CHK011 Is every allowed path listed and every other path refused (closed rule)? [Completeness, Spec §FR-009, Clarifications]
- [x] CHK012 Is "altering a note" defined by measurable fields? [Clarity, Spec §FR-009]
- [x] CHK013 Is the diagnostic named and its message content defined? [Clarity, Spec §FR-010]
- [x] CHK014 Is it stated that unaffected songs and unaffected changes are never refused? [Coverage, Spec §FR-011, §US3/AC3]
- [x] CHK015 Do the refusal and the accepted-proposal path both have acceptance scenarios? [Coverage, Spec §US3]
- [x] CHK016 Is the out-of-scope generation-tool design stated? [Scope, Spec §FR-012, Context]

## Notes

- Fixes during review: merge by the person added to the allowed paths, constraints kind and the altered-note definition added to FR-009.
