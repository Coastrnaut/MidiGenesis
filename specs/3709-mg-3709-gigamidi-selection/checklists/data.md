# Data-Selection Requirements Quality Checklist: MG-3709

**Purpose**: Unit tests for the selection requirements (rules fidelity, counting, determinism, privacy)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/cli.md](../contracts/cli.md)

Ownership: `[x]` means the reviewer judged the criterion met (reviewed by the feature agent at the lead's request).

## Rules fidelity

- [x] CHK001 - Is every rule source pinned by sha256, including the final amendment? [Traceability, Spec Pinned rules]
- [x] CHK002 - Is release evidence defined exactly as amendment 9 (sid non-empty, score >= 0.5, list maximum)? [Clarity, Spec §FR-003]
- [x] CHK003 - Is the genre order G1, G2, G3 with "all values map to one genre" defined, and are Discogs/Last.fm excluded as genre? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the G3 population (whole-CSV G1/G2 rows plus Lakh T1/T2) stated? [Clarity, Clarifications Q2]
- [x] CHK005 - Is it stated that Type and instrument_category are never read? [Completeness, Spec §FR-003, §FR-005]
- [x] CHK006 - Is the content hash defined field by field, with what it ignores? [Clarity, Spec §FR-009]
- [x] CHK007 - Is the Lakh reference set for MD5 and for content hashes stated? [Clarity, Spec §FR-008, Clarifications Q1]
- [x] CHK008 - Is the processing order (eligibility, MD5, read, content, filters) consistent with research-lakh.md section 18? [Consistency, Spec §FR-006, §FR-009]

## Counting

- [x] CHK009 - Is every drop reason named, ordered, and exclusive (one reason per row)? [Completeness, Spec §FR-006]
- [x] CHK010 - Is the identity "drops plus kept equals rows" stated as a measurable outcome? [Measurability, Spec §SC-001]
- [x] CHK011 - Are the expected real counts from research's survey stated for comparison? [Measurability, Spec §SC-003]
- [x] CHK012 - Are per-genre and per-tier counts specified, including drops by genre? [Completeness, Spec §FR-013]

## Determinism and failure handling

- [x] CHK013 - Is byte-identical output across reruns and worker counts required? [Measurability, Spec §FR-015, §SC-002]
- [x] CHK014 - Are refusals defined for pin mismatches, repeated MD5s, outputs in a repository and existing outputs? [Coverage, Spec §FR-002, §FR-014, Clarifications Q5, Contract exits]
- [x] CHK015 - Are missing and unreadable MIDI files covered as counted drops? [Edge Case, Spec Edge Cases]

## Privacy and provenance

- [x] CHK016 - Is it required that the selection record holds no path, MD5, artist, title or per-file value? [Completeness, Spec §FR-013]
- [x] CHK017 - Is it required that no dataset content, path list or per-song row enters a repository, and that tests are synthetic? [Completeness, Spec §FR-014, §FR-016, §SC-005]
- [x] CHK018 - Is the GigaMIDI licence attribution required in the outputs? [Completeness, Spec §FR-013]
- [x] CHK019 - Does the spec use "known released songs" and make no quality claim? [Consistency, Spec title, plan Constitution VI]

## Notes

- `/speckit-implement` reads this checklist but does not change it.
