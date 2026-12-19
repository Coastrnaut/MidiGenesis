# Fidelity Requirements Quality Checklist: Translation fidelity test set

**Purpose**: Review the comparator and evidence-hygiene requirements before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement well written; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every one of the 16 loss categories named with a deterministic classification order? [Completeness, Spec §FR-010, research R4]
- [x] CHK002 Is every one of the 7 amendment-1 normalisations listed, with how the comparator avoids seeing each? [Completeness, Spec §FR-011, research R1-R2]
- [x] CHK003 Are member-list contents (columns, ordering) and the moment they are hashed specified? [Completeness, Spec §FR-002, data-model]
- [x] CHK004 Is what run.json records before the first round trip specified (binary sha256, definition sha256, members sha256)? [Completeness, Spec §FR-015]
- [x] CHK005 Is the import stage defined both with and without an importer (MG-3714 or category 2)? [Completeness, Spec Clarifications]

## Requirement Clarity

- [x] CHK006 Is "part" defined by an exact key (channel, program at first note, drum flag)? [Clarity, Spec §FR-007, research R3]
- [x] CHK007 Is "off grid" under a PPQ change defined arithmetically? [Clarity, Spec §FR-005, research R2]
- [x] CHK008 Is "lossless" defined as an exact set of categories that must be zero, with 13-15 report-only? [Clarity, research R5]
- [x] CHK009 Is the Wilson bound's z value and printed precision fixed? [Clarity, Spec §FR-012, research R6]
- [x] CHK010 Is the set B draw order (hash input, case, ascending) stated unambiguously? [Clarity, Spec §FR-004, research R8]

## Requirement Consistency

- [x] CHK011 Do the spec's report-only items (key, text, CC, bend, aftertouch) match the frozen definition section 2? [Consistency, Spec §FR-008-009]
- [x] CHK012 Are the pass thresholds identical in the spec, the report schema and the definition (A 95% end to end, B 90% conditional)? [Consistency, Spec §FR-012, data-model]
- [x] CHK013 Is the run-of-record timing consistent across spec clarifications, FR-015 and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 Is the planted-test success criterion countable (23 of 23)? [Measurability, Spec §SC-001]
- [x] CHK015 Is byte-identical rerun stated for both rows and report, independent of --jobs? [Measurability, Spec §SC-002, contract]

## Edge Case Coverage

- [x] CHK016 Are same-pitch overlaps, zero-note files, missing chart sources and refusals covered? [Edge Case, Spec Edge Cases]
- [x] CHK017 Is the behaviour defined when a set B source has fewer than 200 fold-0 files or set A is not exactly 400? [Edge Case, contract]

## Evidence Hygiene

- [x] CHK018 Is it stated that per-song rows, member lists and dataset files never enter the repo, with a refusal for outputs inside a Git working tree? [Spec §FR-014]
- [x] CHK019 Are set B examples limited to positions and numbers? [Spec §US2, FR-010]
- [x] CHK020 Is it stated that the committed evidence holds no path, MD5 or per-song row? [Spec §SC-003]
- [x] CHK021 Are tests restricted to synthetic files? [Spec §FR-016]

## Notes

- `/speckit-implement` reads these markers but does not change them.
