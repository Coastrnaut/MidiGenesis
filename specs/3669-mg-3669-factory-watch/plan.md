# Implementation Plan: Song factory detach, restart, watch, stall alarm, needs-a-person list (MG-3669)

**Branch**: `feat/mg-3651-factory-batch` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

The MG-3656/3668 runner gains a single-runner lock with a heartbeat, start-time recovery of attempts left `sending`, an
append-only `events.log` and a `status.tsv` table. New read-only commands `factory watch` (counts, new events once, stall
alarm) and `factory status --attention` (needs-a-person list) read the run folder. `--detach` in `midigenesis_ws` starts
the program's own executable once more without the flag (one allow-listed launch).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC/Clang), CMake presets. **Dependencies**: mg_core (Qt-free) for everything except
the detach launch, which lives in `midigenesis_ws` (Qt Core: `QProcess::startDetached`). **Storage**: files in the run
folder (`runner.lock`, `events.log`, `status.tsv`, `stall.json`). **Testing**: `core.factory_watch` (Qt-free, planted
clock and liveness), `cli.factory_cli_route` extended (fake claude by absolute path). **Platform**: Windows primary,
Linux/macOS through `platform::processStartTime` and `currentProcessId`. **Constraints**: no shell, no network, no real
model; zero automatic decisions on needs-a-person items.

## Constitution Check

- Qt-free core: lock, events, status table, watch and attention are in `src/ai/factory/factory_watch.cpp` (mg_core);
  only the detach start is in `src/cli_ws/factory_detach.cpp`. PASS.
- Offline default / no silent resend: recovery marks `uncertain`, never resends; watch never acts. PASS.
- Process launches only where the threat register allows: one new `surface_allowlist` entry (file
  `src/cli_ws/factory_detach.cpp`, call `QProcess`, justification: starts only this program's own executable with the
  person's own factory arguments, no shell). PASS with the entry.
- Tests use the fake claude and the mock route only. PASS.

## Project Structure

```text
include/midigenesis/ai/factory.h          lock, events, status table, watch, attention declarations
src/ai/factory/factory_watch.cpp          new (mg_core via the src/ai/** glob)
src/ai/factory/factory_run.cpp            lock + heartbeat + recovery + events in runFactory
src/cli/factory_batch_cli.cpp                   watch, status --attention, --detach refused (exit 7) without a host detacher
src/cli/factory_batch_cli.h                     HostRoutes gains an optional detacher
src/cli_ws/factory_detach.cpp/.h          QProcess::startDetached of applicationFilePath()
src/cli_ws/factory_host.cpp, CMakeLists   wire the detacher
docs/architecture/threat-register.json    allowlist entry
tests/core_standalone/factory_watch_check.cpp, tests/core/CMakeLists.txt   core.factory_watch
tests/cli/factory/test_factory_cli_route.cpp   detach, watch --once, stall
docs/cli/README.md                        watch, attention, detach
```

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| New process launch (detach) | AC-1 "runs detached" (parity G-8 guard script) | Asking the person to use `start /b` or `nohup` is a shell step the parity row removes |
