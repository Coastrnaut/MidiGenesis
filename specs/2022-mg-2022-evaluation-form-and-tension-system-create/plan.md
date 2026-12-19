# Implementation Plan: MG-2022 extension network isolation

**Branch**: `feat/g017-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free platform seam (`include/midigenesis/core/net_isolation.h`, one implementation file per platform chosen in
`src/CMakeLists.txt`, like the MG-986 seam) says how to launch a process with no network: Linux installs a seccomp filter
in the child before exec (no_new_privs; `socket` refused with EACCES for every family except AF_UNIX; `io_uring_setup`
refused; x32 and foreign-architecture calls refused); macOS wraps the program in `/usr/bin/sandbox-exec` with a profile
that denies `network*`; Windows and other targets report "not supported, not required". `WorkerLimits` gains `noNetwork`
and `WorkerInfo` gains `networkIsolated`; `WorkerHost::start` applies the seam when asked and refuses
(`worker.isolation`) when isolation is required but unavailable. `ExtensionHost::enable` always asks for it and exposes
`networkIsolated(id)`. Other workers are unchanged.

## Technical Context

**Language/Version**: C++20; Qt 6 (QProcess::setChildProcessModifier on Unix).
**Primary Dependencies**: Linux kernel seccomp-BPF (linux/seccomp.h, linux/filter.h, linux/audit.h, sys/prctl.h); macOS
`sandbox-exec` (system tool).
**Storage**: none.
**Testing**: `tests/qt/extension_isolation_check.cpp` (runner mg_qt_tests) with probe `tests/tools/net_probe_extension.cpp`
(standalone executable, Qt-free), registered in `tests/qt/CMakeLists.txt` as `platform.extension_isolation`.
**Target Platform**: Linux x64/arm64 and macOS arm64 (acceptance); Windows unchanged.
**Project Type**: Qt support library + platform seam.
**Constraints**: mg_core stays Qt-free (seam is Qt-free, in mg_platform); Windows outputs byte-identical; fail closed.
**Scale/Scope**: ~150 lines seam, ~30 lines worker/extension host, one probe, one test.

## Constitution Check

- Principle I (platforms, seams instead of scattered platform macros): pass (implementation chosen by CMake; worker.cpp
  needs one Unix guard for the Qt child-modifier API, as claude_cli.cpp does).
- Offline default / security: pass (strengthens no-network for extensions; fail closed).
- Principle V: pass (probe extension, IPv4 + IPv6, plus forced-unavailable refusal).

## Project Structure

```text
include/midigenesis/core/net_isolation.h
src/platform/net_isolation_linux.cpp | net_isolation_macos.cpp | net_isolation_none.cpp
src/CMakeLists.txt                    seam selection
include/midigenesis/qt/worker.h       WorkerLimits::noNetwork, WorkerInfo::networkIsolated
src/qt/worker.cpp                     apply the seam
include/midigenesis/qt/extensions.h, src/qt/extensions.cpp   noNetwork on enable, networkIsolated(id)
tests/tools/net_probe_extension.cpp, tests/qt/extension_isolation_check.cpp, tests/qt/CMakeLists.txt
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/no-network-launch.md](contracts/no-network-launch.md),
[quickstart.md](quickstart.md). Post-design re-check: pass.
