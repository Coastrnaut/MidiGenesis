# Implementation Plan: E43 validity_levels.json new fixture version after MG-1253

**Branch**: `feat/mg-3586-e43-fixture-v2` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`tests/evidence/mg3586_e43_fixture/mg3586_e43_fixture.cmake` checks the manifest and the fixture without changing
either (FR-001..FR-005). A planted mode runs it on four edited copies and expects each to fail (FR-006). The two tests
are registered in `tests/evidence/CMakeLists.txt` (label evidence, judged by exit code).

## Technical Context

**Language**: CMake 3.25 script, git | **Testing**: CTest | **Storage**: none
**Constraints**: no Python; read-only; LF-normalised digests; exact JSON comparison (`string(JSON EQUAL)`)
**Scale**: 1 script, 1 registration | **Unknowns**: none

## Constitution Check

| Principle | Plan |
|---|---|
| V. Honest verification | planted copies prove each part can fail; missing history fails |
| Frozen fixtures | read only; the old hash stays; no fixture edit |
| Research owns numbers | the check proves 0 numbers changed outside MG-1253's three; it recomputes nothing |

Gate: pass (re-checked after design: pass).

## Design

- Inputs: `-DROOT -DGIT -DWORK [-DMODE=check|planted] [-DMANIFEST] [-DFIXTURE] [-DOLD_COMMIT]`.
- FR-001: `string(JSON GET manifest files validity_levels.json)` equals the LF sha256 of the fixture.
- FR-002: loop over `superseded validity_levels.json[]` for an entry with the old digest, `until` MG-3586, non-empty
  `reason`.
- FR-003: `git cat-file -e <commit>^{commit}` (else "history missing"); `git show <commit>:<path>` to WORK; LF sha256
  equals the old digest.
- FR-004: on the new JSON: the last item of `result.columns` must be `form.section_exact_repeat_share`; remove it; for
  every `result.pieces[i].values` the last item must be 0 and is removed; `result.song.repetition.<new>` must be six
  zeros and is removed; `result.manifest.metric_registry_size` must be 133 and becomes 132;
  `relation_declarations_sha256` must be 28294001... and becomes dbace90d...; then `string(JSON EQUAL)` with the old.
- Planted (FR-006): manifest pinning a zero digest; manifest without the superseded entry; OLD_COMMIT set to a commit
  with a different fixture (the new-version commit 3d9cdfea9); new fixture with one value of piece 0 changed.

## Project Structure

```text
tests/evidence/mg3586_e43_fixture/mg3586_e43_fixture.cmake   # NEW
tests/evidence/CMakeLists.txt                                # registration
```
