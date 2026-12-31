# Implementation Plan: Off Windows, two programs of one person always see each other's lock

**Branch**: `platform/macos-arm64` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5233-mg-5233-posix-lock-folder-per-user/spec.md`

## Summary

The named process lock keeps its form, a small locked file, and moves to one folder per user that doesn't depend on the environment. While older programs may still run, the program also holds the lock file in the old place. All of it lies in one new file of the platform part; Windows is not touched.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: POSIX (`flock`, `mkdir`, `lstat`), on macOS `confstr`; no new library
**Storage**: empty lock files, see [data-model.md](data-model.md)
**Testing**: `core.posix_lock_folder`, a core test in tests/core_standalone, registered off Windows only
**Target Platform**: macOS arm64 and Linux x64
**Project Type**: one part of the Qt-free platform library `mg_platform`
**Performance Goals**: one more open and lock of an empty file per lock; no goal beyond that
**Constraints**: no change of `platform_windows*`, none of the replace and rename functions (MG-5245 works there)
**Scale/Scope**: 11 places use the lock; none of them changes

## Constitution Check

| Principle | Holds because |
|---|---|
| I Native toolchains, Windows byte-identical | the new file is compiled off Windows only; on Windows only a comment in a shared header differs |
| II Offline core without Qt | the platform part stays free of Qt and network |
| III Separate modules | no new dependency; the folder check is internal |
| IV Verified correctness | the exclusion is tested with real second programs |
| V, VI Honest verification | Linux is not run here and is said so; the planted fault is written and not run |
| VII Privacy | no name or content of a guarded file is in the lock file or its name; names are hashes as before |

No violation. Checked again after the design: the same.

## Project Structure

### Documentation (this feature)

```text
specs/5233-mg-5233-posix-lock-folder-per-user/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  analysis.md  converge.md
  contracts/named-lock.md  checklists/  planted-fault.patch
```

### Source Code (repository root)

```text
src/platform/named_lock_posix.h        new: the folder and its check
src/platform/named_lock_posix.cpp      new: the class, moved from platform_posix.cpp and changed
src/platform/platform_posix.cpp        the class is taken out
src/CMakeLists.txt                     the new file in the three lists for systems other than Windows
include/midigenesis/core/platform.h    the comment on the class
tests/core_standalone/posix_lock_folder_check.cpp   new
tests/core/CMakeLists.txt              registers core.posix_lock_folder off Windows
```

**Structure Decision**: own files, because the lead asked for it and MG-5245 changes platform_posix.cpp at the same time.

## What each story needs

- **Story 1**: the fixed folder (R1, R2). Tested with a second program and another `TMPDIR`, and with five programs that count together.
- **Story 2**: the second file in the old place (R3, R4). The test plays the older program with a lock file of its own.
- **Story 3**: the check of the folder (`makeLockFolder`). The test uses folders that it made, and folders of the administrator that every Mac and Linux system has. It asks for the lock itself in each folder that can't be trusted, too.

## Complexity Tracking

Nothing to justify.
