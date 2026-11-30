# Implementation Plan: MG-129 Overnight composition campaign

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement campaign engine, CLI command and scripts/run-campaign.ps1.

## Technical Context

**Language/Version**: C++20 / MSVC 19.51; CMake 4.4 (min 3.25)

**Primary Dependencies**: Qt 6.11.1 msvc2022_64 only where stated; mg_core uses STL only

**Storage**: N/A

**Testing**: CTest + QtTest

**Target Platform**: Windows 11 x64

**Project Type**: library + CLI + desktop app

**Performance Goals**: gate runtime under 10 minutes on the reference host

**Constraints**: offline, no personal paths, no unapproved downloads, deterministic where applicable

**Scale/Scope**: single feature increment

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows | MSVC x64 + Qt 6 only; no WSL/MinGW | PASS |
| II Offline core | mg_core Qt-free; no network | PASS |
| V Test-first evidence | red evidence: .autonomy/evidence/MG-129/red-phase-build.log | PASS |
| VI Honest results | unperformed real checks recorded as pending/blocked | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/evolution/campaign.h
src/evolution/campaign.cpp
src/cli/main.cpp
scripts/run-campaign.ps1
docs/guides/campaigns.md
tests/fixtures/campaign_small.json
tests/unit/test_campaign.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
