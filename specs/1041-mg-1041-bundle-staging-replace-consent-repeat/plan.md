# Implementation Plan: Bundle staging, replace consent and repeat-export byte identity

**Branch**: `round8/mg-1037-1041-smf` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

Make `exportBundle` safe: unique staging folder, refusal of an existing target unless `BundleOptions::replace` is set,
swap with a unique `.previous-<token>` folder and restore on failure, refusal of `..` names, and an `identity` block in
`manifest.json`. Small caller edits: CLI `export --replace`, Studio prompt in `MainWindow::exportBundleTo`, explicit
replace in test programs that re-export into one folder. A new core test program covers every fault case and repeat
identity.

## Technical Context

**Language/Version**: C++20; mg_core (package.cpp) Qt-free; Studio edit in Qt Widgets
**Primary Dependencies**: `exportBundle` (src/export/package.cpp:690-823), `safeFileName` (:122-140), `BundleOptions`
(package.h:88)
**Testing**: new CTest `export.bundle_safety` (program `bundle_safety_check` in `mg_core_tests`, tests/export/bundle_safety/);
targeted: `cli.export*`, `core.*bundle*`, studio album export, parity_check, r6_export_drop_report, gate_reasons,
Studio export tests
**Constraints**: S17 first writer of package.cpp (then MG-1068, MG-1077); MG-1025 must land first (I/O helpers);
mainwindow.cpp is shared (S19, later MG-1077) so the edit stays inside `exportBundleTo`
**Scale/Scope**: 12 fault cases, one identity case

## Constitution Check

| Principle | Status |
|-----------|--------|
| Data safety / no silent destructive action | Pass: no replace without consent; never delete folders not created by the call. |
| V Test-first | Pass: hand-typed outcomes first. |
| Qt-free core | Pass: logic in package.cpp; the prompt is GUI only. |
| Determinism | Pass: identity contract declared and tested. |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/export/package.h        # BundleOptions::replace (false); doc of bundle.exists, bundle.unsafe_name
src/export/package.cpp                       # unique staging/previous tokens, refusal, swap/restore, name check, identity block
src/cli/main.cpp                             # export: --replace flag -> bo.replace
src/gui/mainwindow.cpp                       # exportBundleTo: ask when the target exists (Clarifications text)
tests/export/bundle_safety/
├── CMakeLists.txt                           # mg_test_program(mg_core_tests bundle_safety_check ...), export.bundle_safety
├── bundle_safety_check.cpp                  # fault cases and identity
└── expected.txt                             # hand-typed outcome per case
tests/... (callers re-exporting into one folder)  # set replace explicitly where needed
```

## Design

1. Token: steady-clock hex plus a process-wide counter (same idea as production_midi.cpp:537-539).
2. Order: check name (`..` segment → `bundle.unsafe_name`), parent (`bundle.no_parent`), `finalDir` exists and not
   replace → `bundle.exists`; stage into `<safe>.partial-<token>`; write files (existing order); identity block into
   manifest; if exists and replace: rename final → `<safe>.previous-<token>`; rename staging → final (restore on
   failure); remove previous. Cleanup removes only the staging folder of this call.
3. `failAfterFile` test hook extended with a `failAfterSwap` hook to simulate a failure after the old bundle moved.
4. Identity block: `{"byte_identical": [...], "build_dependent": [...], "audio": "..."}` (Clarifications answer 5).
5. Callers: CLI `{"export", {{"dir","name"}, {"no-audio","replace"}}}`; Studio uses `QMessageBox::question` with
   Replace/Cancel (default Cancel).

## Design of amendment 001 (interrupted replace, 2026-12-12)

6. **No new file on disk.** The folder names are the checkpoints: `<safe>.partial-T` (new copy being written or finished)
   and `<safe>.previous-T` (old bundle moved aside) already say how far a replace came. The exporter rolls back, never
   forward.
7. New file `src/export/bundle_recovery.cpp` with the private header `src/export/bundle_recovery.h`, so `package.cpp` only calls it:
   - token form check (three lower-case hex groups, no leading zeros, the second at least 8 digits), so dates and
     words a person types after `.previous-` never match;
   - search for `<safe>.previous-T` folders; the file system itself compares the names (`fs::equivalent`), so letter case
     follows the volume's rule;
   - completeness: `manifest.json` has schema `midigenesis.bundle` and every listed file is a regular file;
   - put back by one rename, only when the target is missing and one complete folder is the only candidate.
8. **Lock**: the existing `platform::NamedProcessLock` (Windows mutex, POSIX flock), named from the SHA-256 of the
   canonical parent path and the user name. The system releases it when its holder ends. `exportBundle` holds it from the
   last check of the target until the old bundle is removed; the search in step 7 runs again under it. Waiting is
   bounded (`BundleOptions::swapWaitMs`, default 30 s), then `bundle.busy`.
9. **Where the lock does not reach** (other user or computer on a shared folder): a folder rename onto an existing
   bundle fails on every platform, so either the first export's second move or the put-back wins, never both. The
   first export's failure branch now also accepts "the other side already put the old bundle back".
10. `BundleResult::notes` carries plain sentences: bundle put back, left-over previous folder kept. The CLI prints them
    as `bundle_note:` lines, `studio export` as an optional `notes` list, the Studio in its question and status bar.
    Nothing is printed or written for a normal export, and no file in the bundle changes.
11. The Studio calls `recoverInterruptedBundle` before it looks whether the target exists. The recovery catalogue gets
    sentences for `bundle.interrupted` and `bundle.busy`.
12. Tests: `BundleOptions::onSwapStep` (test hook, empty by default) is called at `before_moves`, `between_moves` and
    `after_moves`. A child process ends itself there with `platform::terminateNow`, or waits there for the
    two-exporter case. New file `tests/export/bundle_safety/bundle_interrupted_cases.cpp` in the same test program, with
    its lines in the same hand-typed `expected.txt`.

Constitution re-check for the amendment: pass (no deletion of a person's data, Qt-free core, hand-typed outcomes first, no
new dependency, normal export bytes unchanged).

## Design of amendment 002 (only a bundle may be replaced, 2026-12-12)

13. `existingBundle(parentDir, name)` in `bundle_recovery.cpp` answers nothing, bundle, empty folder or other. `exportBundle`
    refuses "other" at both of its checks; the CLI gives its `--replace` hint, and the Studio its question, only for a bundle
    or an empty folder. The recovery catalogue gets a wording for "not a bundle".

## Complexity Tracking

| Item | Why |
|------|-----|
| Edits outside the plan's file list (cli/main.cpp, gui/mainwindow.cpp, test callers) | FR-004 needs the consent at the callers; each edit is a few lines; reported to the lead (S19 note). |
| Lock plus rename rules (amendment 001) | The lock alone does not reach other users or computers; the rename rules alone would let a second export disturb the first. |
