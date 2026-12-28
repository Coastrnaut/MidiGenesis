# Implementation Plan: a stopped save's own temporary file is cleared at the next save (MG-4970)

**Branch**: `feat/mg-4970-stale-own-temp-files` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`mg::platform::saveAtomic` (src/platform/platform.cpp) names its temporary file `.<target name>.<mark>.<pid>-<n>.tmp`,
where `<mark>` is this computer's mark (spec FR-000). Before it writes, it lists the target's folder once and removes plain
files named `.<target name>.<this mark>.<digits>-<digits>.tmp` whose process id is not this process's and that a new seam
`processKnownGone(pid)` reports gone. Files without a mark or with another mark are kept; with no mark (computer name
unknown) nothing is removed. Removal errors are ignored.

## Technical Context

**Language**: C++20, Qt-free (`mg_core` platform layer). **Platforms**: Windows, Linux, macOS (seam per platform).
**Testing**: `tests/core/util/file_io_check.cpp` (in process, under the test's own temporary root).
**Constraints**: byte-identical outputs on every platform (only the hidden leftovers differ); one folder listing per save.

## Constitution Check

- Qt-free core: the seam lives in src/platform, declared in include/midigenesis/core/platform.h. Pass.
- Platform seams, no scattered `_WIN32`: the per-platform code is in platform_windows.cpp and platform_posix.cpp. Pass.
- Never delete a person's work: only the saver's own name pattern, only of known-gone processes. Pass.
- MG id with full Spec Kit folder: this folder; the ledger binding is the lead's. Pass.

## Design

0. `std::string computerMark()` in platform.h: FNV-1a 64 of the lowercased UTF-8 computer name and installation id as 16
   lowercase hex, "" when one of the two cannot be read; computed once per process. `computerMark(name, installation)` is the
   same rule for given values (tests). The name comes from a per-platform `detail::computerName()`:
   Windows `GetComputerNameExW(ComputerNamePhysicalDnsFullyQualified)`, POSIX `gethostname`; the id from
   `detail::installationId()`: Windows `MachineGuid`, Linux `/etc/machine-id`, macOS `gethostuuid`. When the mark is "", the
   temporary name keeps the old form `.<target name>.<pid>-<n>.tmp` and nothing is cleared.
1. `bool processKnownGone(long long pid)` in platform.h:
   - Windows: `OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION)` fails with `ERROR_INVALID_PARAMETER` → gone; opened and
     `GetExitCodeProcess` gives a code other than `STILL_ACTIVE` → gone; anything else (access denied, a live process) →
     not gone.
   - POSIX: `kill(pid, 0) == -1 && errno == ESRCH` → gone; otherwise (0, EPERM) → not gone.
   - pid <= 0 or larger than the platform's id type → not gone.
2. In `saveAtomic`, before `writeNewFileDurably`: list `target.parent_path()` (error_code overloads, no throw); for
   each plain file (symlink_status regular) whose name matches the pattern exactly (prefix `.` + target name + `.` + this
   mark + `.`, digits, `-`, digits, `.tmp`, no other characters), parse the pid; skip it when it equals `currentProcessId()`; remove it
   when `processKnownGone(pid)`. Errors are ignored.
3. Plants (each red with its own test case): no clearing (kill case, FR-005 a); liveness not checked (own-id case, b, and
   the child that still runs, b2); a
   looser name match (look-alikes, c); mark not compared (another computer's mark, c2).
4. A test switch is not needed: the tests plant files with the id of a process that has ended (a child started and
   waited for) and with the test's own id.

## Project Structure

```text
include/midigenesis/core/platform.h      processKnownGone
src/platform/platform.cpp                saveAtomic clears own leftovers
src/platform/platform_windows.cpp        processKnownGone (Windows)
src/platform/platform_posix.cpp          processKnownGone (POSIX)
tests/core/util/file_io_check.cpp        MG-4970 cases (FR-005 a-c)
tests/cli/group5_midi_export_e2e.cmake   FR-005 d: its retry stays; the attempt no longer leaves a file after the restart
```
