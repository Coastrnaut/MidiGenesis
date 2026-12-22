# Implementation Plan: The offline probe flags any listener of the MCP server, loopback included (MG-3079)

**Branch**: `feat/r7-g001-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The offline probe (`mg_repo_check offline-probe`, MG-297/MG-857) treats a loopback listener as allowed whenever loopback is
allowed, so an MCP server that opened a listener on 127.0.0.1 would pass every test, although MG-184 FR-001 says the server uses
standard input and output only. This feature adds a listener rule: when it is on, any listening TCP socket and any bound UDP
socket of the watched process tree is a violation, on every address; a loopback client connection stays allowed. The rule is a
`watch --deny-listeners` option, is on for the MCP step of the release offline smoke, and is proved by a new mode
`mcp-listeners` (test `backlog.r_idea_23204.ac01`) and planted cases in `--self-test`.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake 3.25
**Primary Dependencies**: none new; the probe's existing platform layer (`offline_probe_os.h`)
**Storage**: none (the smoke's JSON report gains one key per command record)
**Testing**: CTest; `mg_add_repo_check` registrations in `tests/repo_check/batches/r6-282.cmake`
**Target Platform**: Windows x64 (observer reads the connection tables); Linux /proc observer unchanged
**Project Type**: repository tool (`tools/repo_check`), not product code; `mg_core` untouched
**Performance Goals**: the new mode finishes in under 60 s (three short watched runs)
**Constraints**: loopback test sockets only; no network; existing reports byte-identical without the rule
**Scale/Scope**: one source file, one batch registration, one parity record line

## Constitution Check

- Qt-free core: untouched (tool code only). PASS
- Offline default (Principle on network): the change tightens the offline proof; no outbound connection; sockets are loopback.
  PASS
- C++/CMake tooling only, no new Python. PASS
- Goldens: none changed; smoke report adds `deny_listeners` only to records where the rule is on (the MCP step). PASS
- Tests named for the feature; planted faults required (FR-005, FR-006). PASS

## Project Structure

```text
tools/repo_check/checks/offline_probe.cpp     # isListener, isViolation, watch(denyListeners), --deny-listeners,
                                              # smoke MCP step, mcp-listeners mode, child connect N, planted cases
tests/repo_check/batches/r6-282.cmake         # backlog.r_idea_23204.ac01 (WIN32 AND TARGET midigenesis_mcp)
tests/repo_check/parity/r6-282.json           # the new test name listed under check offline-probe (batch parity)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row if the core gate filter drops the test
```

**Structure Decision**: everything stays in the probe's own file; the platform layer is not changed (the existing `child
seeded` helper already opens a loopback listener; `connectOnce` already makes a loopback client connection).

## Complexity Tracking

None.
