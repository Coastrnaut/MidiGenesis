# Implementation Plan: MG-297 Offline release regression

**Branch**: `worktree-agent-a7c66f2a9f3c2a8f9` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/297-mg-297-offline-release-regression/spec.md`

## Summary

A re-runnable PowerShell orchestrator (`scripts/release_regression.ps1`) runs the 11 regression steps with raw
logs, SHA-256 hashes and a run manifest (same evidence model as `scripts/run-gates.ps1`, MG-007). Two
standard-library Python tools do the checking: `scripts/offline_probe.py` (per-process TCP/UDP endpoint observer
through the Windows IP Helper API via `ctypes`, a counting proxy sink, environment scrubbing, and the CLI / MCP /
studio smoke) and `scripts/evidence_map.py` (maps MG-137..MG-301 to ledger evidence and evidence directories,
verifies recorded log hashes, flags unmapped IDs). Fast self-tests and a build-tree offline smoke join the
default CTest suite; the full regression is opt-in.

## Technical Context

**Language/Version**: PowerShell 5.1 (orchestrator), Python 3 standard library (`-I`), CMake/CTest/CPack
**Primary Dependencies**: none new; Windows `iphlpapi.dll` (GetExtendedTcpTable / GetExtendedUdpTable) and
`kernel32.dll` (CreateToolhelp32Snapshot) via `ctypes`
**Storage**: run directory `.autonomy/evidence/MG-297/<run-id>/` (logs, `manifest.json`, `offline-smoke.json`,
`evidence-map.json`, `evidence-map.md`)
**Testing**: CTest entries calling Python test scripts under `tests/scripts/`
**Target Platform**: Windows 10/11 x64, no administrator rights
**Project Type**: build/release tooling (no product code change)
**Performance Goals**: fast tests < 60 s total; observer samples every 5 ms
**Constraints**: zero outbound connections (tests only use loopback); `mg_core` untouched; no ledger writes
**Scale/Scope**: 165 feature IDs; 11 steps; ~6 smoke commands

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native Windows toolchain | Pass: MSVC presets, CPack ZIP, PowerShell/Python only as build tooling (no GUI). |
| II Offline deterministic core | Pass: the feature proves offline behaviour; tests use loopback only; core not touched. |
| III Safe optional integrations | Pass: provider keys/proxy variables stripped from smoke children; no provider enabled. |
| IV MIDI correctness | Pass: smoke runs `validate` on the generated MIDI. |
| V Test-first evidence | Pass: red-phase log recorded before implementation; raw logs + hashes per step. |
| VI Honest quality | Pass: failures and skipped steps never reported as passed; sampling limit documented. |
| VII Provenance/privacy | Pass: env values never printed; no user-profile paths written to tracked files. |

Post-design re-check: unchanged, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/297-mg-297-offline-release-regression/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/release-regression-cli.md
└── checklists/requirements.md, checklists/release-regression.md
```

### Source Code (repository root)

```text
scripts/release_regression.ps1     # orchestrator (11 steps, manifest, verdict)
scripts/offline_probe.py           # observer, proxy sink, smoke runner, selftest
scripts/evidence_map.py            # round-2 evidence mapping check
tests/scripts/test_offline_probe.py
tests/scripts/test_evidence_map.py
tests/CMakeLists.txt               # governance.offline_probe_selftest, governance.evidence_map[_negative], release.offline_smoke
docs/release/offline-regression.md # how to run, outputs, limits
docs/research/round2-musical-intelligence.md  # implementation note (local SDK header provenance)
```

**Structure Decision**: tooling lives beside `run-gates.ps1` and `check_package.py`, which it reuses (package
check) rather than replaces. Product code and package contents do not change.

## Gate

Raw logs of one full run in `.autonomy/evidence/MG-297/<run-id>/`; targeted CTests
`-R "offline_probe|evidence_map|offline_smoke"` in Release and Qt-free core build; red-phase log.

## Complexity Tracking

None.
