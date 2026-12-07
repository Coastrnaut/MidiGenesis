# Implementation Plan: Linux Qt services (MG-990)

**Branch**: `feat/mg-989-991-linux-qt-hosts` (group L3) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/990-mg-990-linux-qt-services/spec.md`

## Summary

Give the Qt service layer and the workspace adapter real Linux branches where they had none or a Windows-only body:
the project lock gets a POSIX implementation (open-file-description lock on the same lock byte, same description JSON
and the same diagnosis text, now shared by both platforms); the FluidSynth and projectM loaders get a Linux branch
(absolute path, Linux library name, ELF64 x86-64 shared-object image check, dlopen with RTLD_NOW | RTLD_LOCAL); a small
portable helper (native_library) holds the library-name and image checks so they are tested on every platform. The
sandbox and native MIDI ports keep their existing refusals on Linux (verified by test). Windows code paths keep their
calls, codes and messages.

## Technical Context

**Language/Version**: C++20 (MSVC; GCC/Clang on Linux)
**Primary Dependencies**: Qt 6 Core; POSIX (fcntl, dlfcn) on Linux; `${CMAKE_DL_LIBS}`
**Storage**: `<dir>/workspace.lock` (unchanged format)
**Testing**: `qt.r7_linux_services` (mg_qt_tests runner, links mg_qtsupport and mg_workspace_qt)
**Target Platform**: Windows x64 (byte-identical), Linux x64
**Constraints**: no downloads, no dialogs, mg_core Qt-free, Windows unchanged
**Scale/Scope**: 5 source files changed, 2 new (native_library.h/.cpp), 1 test

## Constitution Check

- I: Windows paths unchanged; Linux per the 2026-12-06 amendment. PASS
- II: no network, nothing downloaded; sandbox refusal keeps the offline rule. PASS
- III: optional libraries loaded only from a user-given absolute path with checks first. PASS
- IV: MIDI output path unchanged. PASS
- V: test written with planted images and a real lock file. PASS
- VI: Linux-only cases skip with a named reason on Windows; no Linux run is claimed from the agent machine. PASS
- VII: lock description carries no host, user or path. PASS

## Project Structure

```text
include/midigenesis/qt/native_library.h   # new: LibraryFormat, hasLibraryFileName, libraryImageProblem (+ POSIX open/symbol/close)
src/qt/native_library.cpp                 # new
src/qt/fluidsynth_loader.cpp              # windows.h only on Windows; Linux load branch
src/qt/projectm_library.cpp               # Linux load branch, dtor, initGlew "not_loaded"
src/qt/CMakeLists.txt                     # UNIX: ${CMAKE_DL_LIBS}
src/workspace_qt/project_lock.cpp         # shared diagnosis helpers; POSIX branch (open, F_OFD_SETLK, pread/pwrite)
tests/r7/linux_qt/test_r7_linux_services.cpp, linux_qt.cmake
```

src/qt/sandbox.cpp and src/qt/midi_devices.cpp keep their non-Windows refusals (no code change needed beyond review).

## Out of scope (follow-ups reported to the lead)

- Linux worker sandbox (namespaces, resource limits); ALSA sequencer MIDI ports.

## Complexity Tracking

None.
