# Implementation Plan: MG-1123 Protected fold after X06 and the legal moves (F43-E)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after X06, amendment 11 a, MG-1113, MG-1121, MG-1100 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Phase A (tools, before any fold):
1. `mg_repo_check locator-rows` (`tools/repo_check/checks/locator_rows.cpp`): parse the locator tables (markdown table
   rows `| path | commit | blob | sha256 | new home |` under a fixed heading `## Locator table` in the engineering manual
   history section and in the paper README's RC1 closeout section); for each row read the blob at `commit:path` from git
   objects (one `git cat-file --batch` child process fed all rows), compare blob id and sha256; `--self-test` plants a
   wrong sha256 and a missing blob.
2. `mg_repo_check fold-readers` (`fold_readers.cpp`): given a wave list file, search src, include, tools, tests, cmake,
   scripts, .github, CMakeLists.txt, CMakePresets.json for each path (exact string), excluding the locator tables and
   frozen test-input copies listed in an allow file; any hit fails.
3. CTest `governance.r8_locator_rows`, `governance.r8_fold_readers`, `governance.r8_licence_texts` in
   `tests/repo_check/batches/mg-1123-fold.cmake`.

Phase B (legal moves, one commit):
4. Fold the two texts into `docs/licenses/THIRD_PARTY_NOTICES.md` between marker lines with their sha256; update
   `cmake/MidiGenesisInstall.cmake` fallback to extract, verify and install them; update the macOS CI comment; remove
   `docs/licenses/texts/`.
5. Move `docs/licenses/dependencies.json` to `resources/licenses/dependencies.json` (git mv, bytes unchanged); repoint
   `sbom.cpp`, `distribution.cpp`, `musicxml_xsd_skip_reason_check.cmake`, the string in `src/export/package.cpp`;
   update any golden holding the string with a reason; `tests/repo_check/r6-281/` copy unchanged.
6. `governance.r8_licence_texts`: extract both blocks, sha256 equal to the base copies' recorded values; `LICENSE`
   sha256 equal to base; install test `packaging.licence_files` compares installed files with the recorded hashes.

Phase C (fold waves, after amendment 11 a):
7. Build the wave lists from `disposition-list.tsv` rows R04 (25), R08 (122), R09 (58) less registration paths,
   grouped by area (round6 contracts and freeze records; ledger-cited evidence by round; protocol; round6 run inputs;
   E17 variants). Name lists are filtered with `grep -iv holdout`.
8. Per wave: owner approval per path (verbatim, time) in the implement notes; readers repointed (ledger tools read
   R08 evidence from git objects at the recorded commit); locator rows written; E17 variants `git mv` to
   `tests/fixtures/r6/e17-transition-variants/` with `manifest.sha256` re-verified; `git rm` the rest;
   `governance.r8_locator_rows`, `governance.r8_fold_readers`, pins and holdout-seal tests, `mg_ledger
   registration-unchanged`; batch gate; new count record N on the wave commit (MG-1126's count tool).
9. Archive tag: only on the owner's separate authorization, on the last commit holding every fold path.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake 3.25 | **Testing**: the three new governance tests,
`packaging.licence_files`, `governance.sbom*`, `governance.distribution*`, `regression.musicxml_xsd_skip_reason`,
pins-manifest and holdout-seal tests, `mg_ledger registration-unchanged` | **Target Platform**: Windows x64 record;
Linux, macOS CI | **Constraints**: registration files byte-unchanged; `LICENSE` unchanged; holdout rule; no tag without
separate authorization | **Scale/Scope**: tools about 4 h; legal moves about 2 h; waves by owner approval

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ checks, CMake install) | PASS |
| II Offline | PASS |
| V Evidence (planted rows, licence hashes) | PASS |
| VII Provenance (locator rows from git objects) | PASS |
| Licence (MIT preserved; third-party texts complete) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/locator_rows.cpp, fold_readers.cpp (new)
tests/repo_check/batches/mg-1123-fold.cmake (new)
docs/licenses/THIRD_PARTY_NOTICES.md (texts folded in)
resources/licenses/dependencies.json (moved)
cmake/MidiGenesisInstall.cmake, src/export/package.cpp, tools/repo_check/checks/{sbom,distribution}.cpp,
tests/cmake/musicxml_xsd_skip_reason_check.cmake (repointed)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| one `git cat-file --batch` child in `locator-rows` | rows must resolve from git objects (count record step 6) | reading the working tree (rejected: the files are gone by design) |
| feature size over 3 h | phases A-C | split at allocation: A+B one id, C waves recorded under this id (cycle-time rule 7) |
