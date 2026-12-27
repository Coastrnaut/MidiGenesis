# Implementation Plan: Recovery text for a refused redirect (MG-3461)

**Branch**: `feat/mg-3437-3462-cli-messages` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Add recovery entries (cause + action, fixed text) for `net.redirect` and every other network refusal code the network
layer (`src/qt`) raises, to the Qt-free catalogue `src/shell/recovery.cpp`. Add a CTest check, `core.net_recovery_codes`,
that collects every quoted `net.<name>` literal in `src/qt` (except `net.ok_*`) and fails naming any code without an
`Entry{"net.<name>"` in the catalogue; a self-test runs it with a planted file raising `net.planted` and requires the
failure.

## Technical Context

**Language/Version**: C++20 (catalogue), CMake 3.25 script mode (check)
**Primary Dependencies**: none new; `mg_core` stays Qt-free (`src/shell` is core)
**Storage**: N/A
**Testing**: CTest: `core.shell_recovery` (existing, code count 28 -> 46 and sentence rules), `core.net_recovery_codes`
and `core.net_recovery_codes_planted` (new)
**Target Platform**: Windows x64 of record; Linux/macOS unchanged
**Project Type**: desktop app + core library
**Performance Goals**: N/A (catalogue lookup)
**Constraints**: one sentence each, at most 160 characters, no path separator, no code-like token (existing rule of
`core.shell_recovery`); no facts inserted into network texts
**Scale/Scope**: 18 new entries, 1 script, 2 tests

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Offline, deterministic core: text only, Qt-free core unchanged in dependencies. PASS
- III Safe integrations: no behaviour change of the network layer; redirects are still refused. PASS
- V Proportionate verification: targeted tests plus a planted failure. PASS
- VII Privacy: fixed text, no key, payload or address. PASS

## Project Structure

```text
src/shell/recovery.cpp                         # 18 net.* entries + their sentences
tests/core_standalone/shell_recovery_check.cpp # count 46, net group counted
tests/core_standalone/net_recovery_codes.cmake # new check (script mode)
tests/core_standalone/fixtures/net_planted.cpp.txt # planted source raising net.planted
tests/shell.cmake                              # registers the two new tests
```

**Structure Decision**: extend the existing catalogue and its test registration file; no new library.

## Complexity Tracking

None.
