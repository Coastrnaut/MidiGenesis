# Safety Requirements Quality Checklist: Copy-only private backup (MG-1807)

**Purpose**: Unit tests for the requirements of the copy-only rule, the exclusions, sealed-path handling and the owner step
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Copy-only rule

- [ ] CHK001 - Is every destructive action (delete, move, purge, rename, overwrite) explicitly ruled out at the destination? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the outcomes for an existing destination file (identical vs different) both specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the partial-copy failure case specified so no half-written file remains? [Coverage, Spec §Edge Cases]

## Exclusions

- [ ] CHK004 - Are the key and token names and types enumerated rather than described loosely? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is the size limit stated as an exact byte count, with the allowed option range? [Clarity, Spec §FR-004]
- [ ] CHK006 - Are the sealed-set and key-path folder rules stated by path, with the "not entered" requirement? [Completeness, Spec §FR-005]
- [ ] CHK007 - Is the reason used when an entry matches more than one rule defined? [Ambiguity, Gap]
- [ ] CHK008 - Are non-regular entries (links) addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK009 - Is the listing format of each exclusion (relative path, reason, size where relevant) specified? [Completeness, Spec §FR-006]

## Refusals and boundaries

- [ ] CHK010 - Are nested or equal source/destination folders refused before any copy? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is a source path inside the sealed set or a key folder refused before anything is read? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is the owner's commit and push step stated, with no repository command run? [Completeness, Spec §FR-007]
- [ ] CHK013 - Is the dry run defined to produce the same lists and write nothing? [Clarity, Spec §FR-008]

## Acceptance and assumptions

- [ ] CHK014 - Do the success criteria state measurable counts for deletions, exclusions and unlisted sealed contents? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK015 - Is the stand-in-only rule for tests stated (no real keys, no sealed data, no dataset)? [Assumption, Spec §FR-009]
- [ ] CHK016 - Is "sealed set" defined in terms a person can apply without reading other documents? [Clarity, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
