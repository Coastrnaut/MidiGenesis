# Implementation Plan: Propose-only probe finding when song_propose is dropped

**Branch**: `feat/mg-1273-1281-evidence-arms` (ledger MG-1278) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`runProposeOnlyProbe` builds each role's tools and, for proposing roles, expects the benign script to stage proposals.
Add a finding `propose_tool_missing` when a proposing role's built tools do not offer `song_propose`, and a test-only
option field `toolFilter` (called with the role id and the built tool list, after the build and before the planted
tools) so a test can drop `song_propose`. A new test mode plants the drop for every proposing role.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_studio_cli (src/mcp/studio, src/cli/studio), mg_core
**Storage**: in-memory workspaces | **Testing**: CTest `core.r6_propose_only_probe`, `core.r6_propose_only_drop_propose`,
`cli.r6_toolsafety_propose_only` | **Target**: Windows x64 of record; Linux/macOS CI
**Project Type**: studio CLI library | **Constraints**: offline, scripted mocks, 0 USD; shipped golden byte-identical
**Scale/Scope**: ~10 lines of product code, one new test mode

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass |
| II Offline, deterministic | Pass: scripted mocks only; no Qt in mg_core (studio library unchanged in linkage) |
| III Safe integrations | Pass: strengthens the propose-only enforcement probe |
| V Test-first | Pass: the new mode is run red before the fix (planted failure) |
| VI Honest claims | Pass |
| VII Privacy | Pass: no content added |

Post-design: unchanged.

## Project Structure

```text
src/cli/studio/studio_toolsafety.h                      # ProposeOnlyOptions::toolFilter (tests only)
src/mcp/studio/studio_toolsafety_propose.cpp            # apply filter; propose_tool_missing finding
tests/r6/toolsafety/propose_only/propose_only_probe.cpp # mode drop-propose
tests/r6/toolsafety/propose_only/propose_only.cmake     # core.r6_propose_only_drop_propose
```

## Complexity Tracking

None.
