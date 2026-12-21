# Implementation Plan: macOS durable flush asks the drive to empty its cache

**Branch**: `feat/g-album-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One POSIX flush routine replaces the three fsync calls of the atomic save (the temporary file in `writeNewFileDurably`,
`flushFileDurably`, the folder in `flushNaming`). On macOS it asks `fcntl(fd, F_FULLFSYNC)` first and falls back to `fsync` when that
fails; on Linux it is `fsync`, as now. Process-wide counters (full asked, full refused, plain) and a test-only plant switch (plain flush
only) are exposed in `midigenesis/core/platform.h`; on Windows the counters read 0 and the switch does nothing, the flush code is
untouched.

## Technical Context

**Language/Version**: C++20, POSIX and Win32 platform seam (mg_core, no Qt)

**Primary Dependencies**: none new (`<fcntl.h>` is already included)

**Storage**: none

**Testing**: CTest `core.util_save_full_flush` (`util_file_io_check full_flush`: macOS full flush on file and folder, the planted
plain-only save rejected by the same check; Linux plain only; Windows skipped with a note) and `core.util_save_cut_off`
(`util_file_io_check cut_off`: RLIMIT_FSIZE below the new size, SIGXFSZ ignored, the save fails, the original byte-identical, no
temporary file; Windows skipped); the existing `core.util_save_atomic_faults`, `_kill`, `core.util_replace_file`, `core.util_place_new_file`

**Target Platform**: macOS arm64 (the change), Linux x64 and Windows x64 (unchanged)

**Constraints**: Windows code path and outputs byte-identical; crash and kill behaviour unchanged; the durable append untouched

**Scale/Scope**: platform_posix.cpp (one routine, three call sites, counters), platform_windows.cpp (two trivial functions), platform.h
(declarations), file_io_check.cpp (two modes), tests/core/CMakeLists.txt (two tests)

## Constitution Check

| Rule | Result |
|---|---|
| I Native toolchains, Windows of record | Pass: Windows flush untouched; macOS change compile-checked here only, proven on the Mac |
| II Qt-free core | Pass: platform layer only |
| V Honest verification | Pass: the macOS proof is stated as pending a Mac run; no claim from Windows |

Checked again after the design: no change.

## Design notes

- `durableSync(int fd)`: Apple and not planted: count fullAsked, `fcntl(fd, F_FULLFSYNC) == 0` -> 0; else count fullRefused. Then count
  plain and return `fsync(fd)`. The EINTR loop of `flushNaming` stays around the call.
- Counters: `std::atomic<std::uint64_t>` in platform_posix.cpp; `DurableFlushCounts durableFlushCounts()`.
- Plant: `void setPlainFlushOnlyForTest(bool)` (an atomic bool); when set, `durableSync` skips the full flush, which is what an
  fsync-only build does.
- The check used by the test: `macFullFlush(before, after)` = `after.fullAsked - before.fullAsked >= 2`.
