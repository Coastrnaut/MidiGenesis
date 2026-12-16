# Parity Requirements Checklist: Canonical MIDI and the MG Chart parity tool

**Purpose**: Unit tests for the requirements of the canonical listing, the comparison and the parity command
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.
Reviewed by the feature agent on 2026-12-14 under the lead's standing instruction to evaluate before analyze.

## Canonical coverage

- [x] CHK001 Does the listing name every item the brief lists (PPQ, ordered tracks with empty lanes, names, channels, same-tick order, onsets and offs, pitch, velocity, programs, CC, bends, tempo, metre, markers)? [Completeness, Spec §FR-002]
- [x] CHK002 Is what the listing leaves out written down as a closed list tied to a rules name? [Clarity, Spec §FR-003]
- [x] CHK003 Is the treatment of note-on with loudness 0 and of running status stated? [Clarity, Spec §FR-001]
- [x] CHK004 Is the order of events at one tick defined (file order, not sorted)? [Clarity, Spec §FR-002]
- [x] CHK005 Is which track-name event names a track defined when there are several? [Edge Case, Spec §FR-002]
- [x] CHK006 Is the hash input defined exactly (listing text with the rules name first)? [Measurability, Spec §FR-004]

## Independence

- [x] CHK007 Is it a requirement that the decoder shares no code with the writer and that the build never reads the delivered file? [Completeness, Spec §FR-007]
- [x] CHK008 Is raw byte equality kept apart from the canonical verdict? [Consistency, Spec §FR-005]

## Causes and first difference

- [x] CHK009 Is every non-matching outcome mapped to one cause from a closed list, each defined? [Completeness, Spec §FR-010]
- [x] CHK010 Is the first difference's content defined for event, track-count and header differences? [Clarity, Spec §FR-006, Edge Cases]
- [x] CHK011 Are "mismatched" and "failed" totals defined so they cannot overlap? [Clarity, Spec §FR-011]
- [x] CHK012 Is it stated that a failing row does not stop later rows? [Coverage, Spec §US2/AC2-3, SC-004]

## Manifest and table contract

- [x] CHK013 Are the manifest columns, header rule and path resolution defined? [Completeness, Spec §FR-008]
- [x] CHK014 Are the table columns and row order defined? [Completeness, Spec §FR-009]
- [x] CHK015 Is a malformed manifest (column count, missing column, unknown dialect) handled with a named exit and line? [Edge Case, Spec Edge Cases, §FR-011]
- [x] CHK016 Is the outcome reporting consistent with the studio convention (verdict in the result, exit 0)? [Consistency, Spec §Clarifications, §FR-011]

## Refusals and non-functional

- [x] CHK017 Are holdout paths refused before any read, for the manifest, listed files and output? [Coverage, Spec §FR-012]
- [x] CHK018 Is replacing an existing table guarded? [Edge Case, Spec §FR-012]
- [x] CHK019 Is the offline, no-provider rule stated? [Completeness, Spec §FR-013]
- [x] CHK020 Is the shared registry change (command table) assigned to the integration lane rather than left implicit? [Dependency, Spec §Assumptions]

## Notes

- Fixes made during review: defined `rebuilt_empty` and `delivered_unreadable` (FR-010), the mismatched/failed split (FR-011), and the malformed-manifest cases (Edge Cases).
