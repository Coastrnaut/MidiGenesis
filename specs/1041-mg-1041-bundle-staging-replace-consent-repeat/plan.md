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

## Complexity Tracking

| Item | Why |
|------|-----|
| Edits outside the plan's file list (cli/main.cpp, gui/mainwindow.cpp, test callers) | FR-004 needs the consent at the callers; each edit is a few lines; reported to the lead (S19 note). |
