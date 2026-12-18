# Implementation Plan: Evidence-build record for build inputs changed after EBR-007

**Branch**: `feat/mg-3585-evidence-build-record` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

One CMake script check, `evidence.mg3585_record`, reads the two records and the repository with git and fails on any
mismatch (FR-001..FR-003). A planted mode runs the same check on four edited copies in the build folder and expects each
to fail (FR-005). Nothing in the records, the waiver or `mg_evidence` changes (FR-004).

## Technical Context

**Language**: CMake 3.25 script (`cmake -P`), git | **Testing**: CTest, label evidence, exit-code judged
**Constraints**: no Python (repo rule), never reads out/r6-holdout, no network; LF-normalised digest for the MG-769 file
**Scale**: 1 script, 1 registration

## Constitution Check

| Principle | Plan |
|---|---|
| V. Honest verification | planted copies prove the check can fail; missing history fails |
| Frozen records | read only; no record edit |
| Holdout | only the committed hash file the record names is hashed at the source commit |

Gate: pass (re-checked after design).

## Design

- Inputs: `-DROOT` (repo), `-DGIT`, `-DWORK`, optional `-DREC`/`-DBASE` (paths of the two records, defaulting to the
  committed ones), `-DMODE=check|planted`.
- check: `string(JSON)` reads the MG-3585 record. FR-001: `file(READ)` the MG-769 file, replace CRLF by LF,
  `string(SHA256)`, compare with `supersedes.sha256`; `supersedes.path` must be the MG-769 path. FR-002: schema,
  feature, 40-hex source commit, `git merge-base --is-ancestor <sc> HEAD` (rc 0), configuration names exactly the three
  with `build_type` Release, `held.status` starting "recorded, not live". FR-003: `git show <sc>:<path>` into a WORK file
  for `fixture_set.path` and `holdout_hash_file.path`, `file(SHA256)`, compare. Missing commit: fail "history missing".
  Prints `mg3585_record: OK`.
- planted: write four copies into WORK (MG-769 file with a changed byte; record with a wrong fixture digest; with a
  wrong source commit; with one configuration removed), run the script in check mode on each with `execute_process`,
  require a non-zero exit and the named field in the output.

## Project Structure

```text
tests/evidence/mg3585_record/mg3585_record.cmake   # NEW
tests/evidence/CMakeLists.txt                       # two add_test lines
```
