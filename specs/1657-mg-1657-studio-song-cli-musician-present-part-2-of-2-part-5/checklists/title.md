# Title checklist: requirements quality

**Purpose**: Check that every file gets exactly one title
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is it defined which name counts when the file has several? [Clarity, Spec FR-001]
- [X] CHK002 Is the fallback defined, with its treatment of dots? [Clarity, Spec FR-002, Edge Cases]
- [X] CHK003 Is "no name" defined? [Clarity, Spec FR-003]
- [X] CHK004 Are length and encoding limits given? [Completeness, Spec FR-004]
- [X] CHK005 Is the effect on stored songs and hashes stated? [Completeness, Spec Assumptions]
- [X] CHK006 Are all places of use named, and the exception? [Coverage, Spec FR-005]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: the first track, the last name that is not blank
- CHK002: Met: without the last extension, with an example
- CHK003: Met: blanks and "Untitled" in any case
- CHK004: Met: 200 bytes, UTF-8, Latin-1 otherwise
- CHK005: Met: nothing stored changes; new imports can get another hash
- CHK006: Met: three places, and the new version of a song keeps its title
