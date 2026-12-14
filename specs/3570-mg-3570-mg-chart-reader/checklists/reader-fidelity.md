# Reader Fidelity Checklist: MG Chart reader

**Purpose**: requirements-quality review of builder equality, spans, IDs and purity before tasks
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sufficient; it does not mean code is done. Evaluated by the
feature agent at the lead's standing request (CLAUDE.md: checklists reviewed before analyze).

## Requirement Completeness

- [x] CHK001 Is the reference behaviour named precisely enough to be reproducible (which builder file, which date)? [Completeness, Spec §Assumptions, research R1]
- [x] CHK002 Are both dialects' differences listed item by item rather than described in general? [Completeness, research R5]
- [x] CHK003 Are all three funk lenient readings stated with an example each? [Completeness, Spec §US2, FR-003]
- [x] CHK004 Is the older PART form's lane assignment covered for industrial and its refusal for funk? [Completeness, Spec §US1-3, US2-4]
- [x] CHK005 Are all section-line forms (patterns, derived lanes, mute, TEMPO, METRE, SWING) required to be kept? [Completeness, FR-005]

## Requirement Clarity

- [x] CHK006 Is "located diagnostic" defined with line and column units? [Clarity, FR-009, Clarifications]
- [x] CHK007 Is the stable ID scheme defined for patterns, events and occurrences? [Clarity, US3, research R4]
- [x] CHK008 Is the diagnostic wording requirement explicit (same words, same line, first 90 characters)? [Clarity, FR-002, US1-2]

## Requirement Consistency

- [x] CHK009 Is the format name used consistently (MG Chart, .mgchart) with no "MGL-lite"? [Consistency, FR-010]
- [x] CHK010 Do the reader's scope and MG-3571..3574 scopes avoid overlap (no notes, no writing here)? [Consistency, Context, FR-011]

## Acceptance Criteria Quality

- [x] CHK011 Can diagnostics equality be measured over the corpus with a stated comparison (count, line, wording)? [Measurability, SC-001]
- [x] CHK012 Is determinism measurable (two reads, identical IDs and spans)? [Measurability, SC-003]

## Edge Case Coverage

- [x] CHK013 Are missing END OF SONG, text after it, fences and comment forms addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is the handling of invalid UTF-8 and Unicode whitespace specified? [Edge Case, research R2]
- [x] CHK015 Are wrong-length lines and the commas inside skip= addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK016 Is purity (no file, network, provider, AI or MIDI access) a requirement rather than an aside? [Security, FR-007, SC-004]
- [x] CHK017 Is the test deferral under the BUILD-1000 rule recorded as an assumption, not hidden? [Assumption, Spec §Assumptions]
- [x] CHK018 Is the wrongly named dialect case decided (no guessing, no switching)? [Ambiguity resolved, Clarifications]

## Notes

- All items met on review; FR-011 was moved below FR-010 for order (wording only).
