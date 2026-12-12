# Implementation Plan: MG-1124 Registration file fold after closeout (F43-E2)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after X06 and MG-1123 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Shared locator parser: `tools/repo_check/locator.{h,cpp}` (from MG-1123's `locator_rows.cpp`), compiled into
   `mg_ledger` and `mg_evidence` as a source file. Rows are `| path | commit | blob | sha256 | new home |` under
   `## Locator table`.
2. `tools/ledger/repath.cpp` `cmdRegistrationUnchanged`: when a base registration path is absent at the head, look up its
   locator row. If the row's blob at `commit:path` equals the base blob, report `folded (locator <commit10>)` and count
   the path unchanged. Otherwise report it as `removed` or `changed` as before. `kRegistrationFixed` stays unchanged.
3. `tools/evidence` (`claims.cpp`, `entries.h`, `freeze.h`, `reproduce.cpp`) and `scripts/experiments/freeze.py`: an
   absent registration path is read through the locator row (`git cat-file blob <blob>`). freeze.py reads the row
   table with a few lines of plain parsing, so parity with the C++ stays testable.
4. Test fixtures: `tests/fixtures/registration/{claim-table-rules.md, order-profiles.md, order-profiles.frozen.json,
   seam-metrics.md, seam-metrics.frozen.json}.frozen`. Each is byte-identical, `-text`, and pinned in
   `tests/fixtures/registration/pins.json`. `tests/harness/entry_root.h`, `tests/r6/album_arc/order_profiles_frozen.cmake`
   and `tests/core/CMakeLists.txt` are repointed to them.
5. Tests:
   - `governance.ledger_registration_fold` plants 3 cases on temporary repos: a folded path with a resolving row
     (pass), a folded path with no row (fail), and a row with a wrong sha256 (fail).
   - The existing `evidence.r7_freeze` and `governance.r7_freeze_parity` tests gain a folded-rules case.
   - The fold-readers allow file lists the comments and the message.
6. Wave:
   - Record the owner's approval for each of the 5 paths.
   - Write the locator rows (the commit is the last commit that holds the files).
   - `git rm` the 5 files.
   - Run `governance.r8_locator_rows`, `mg_ledger registration-unchanged --base <pre-fold> --head <wave>`, the reader
     tests and the batch gate.
   - Write a new count record.
   - If any of these fails, revert the wave commit.

## Technical Context

**Language/Version**: C++20 (`mg_ledger`, `mg_evidence`), CMake 3.25; Python only in the existing experiment script
(`freeze.py`, a few lines) | **Testing**: as above, plus the existing ledger repath tests | **Target Platform**:
Windows x64 record; Linux and macOS CI (full-history checkout) | **Constraints**: `scripts/experiments/frozen.json`,
`multiplicity_registry.json` and the deviation logs stay byte-unchanged; Windows outputs stay byte-identical; holdout
rule | **Scale/Scope**: about 3 h of tools; 1 wave

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS |
| V Evidence (planted cases, byte-identical readers) | PASS |
| VII Provenance (registration resolved from git objects) | PASS |
| Python limits (only a small change to an existing experiment script) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/locator.h, locator.cpp (shared parser)
tools/ledger/repath.cpp
tools/evidence/{claims.cpp, entries.h, freeze.h, reproduce.cpp}; scripts/experiments/freeze.py
tests/fixtures/registration/*.frozen, pins.json
tests/harness/entry_root.h, tests/r6/album_arc/order_profiles_frozen.cmake, tests/core/CMakeLists.txt
tests/ledger/ (registration fold cases)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| shared parser linked into two tools | one row grammar for the ledger and the evidence tools | two parsers (rejected: drift) |
