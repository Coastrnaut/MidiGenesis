# Implementation Plan: Mark unsupported change summary (MG-2516)

**Branch**: `feat/r7-g136-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

While `proposalDetail` walks the base and candidate notes, it also collects every (track, bar) in which a changed note
sounds, from both versions. After the walk it checks each recorded finding against that set and stores one summary check
per finding plus a whole-summary flag. `ProposalDetail::text()` adds lines only for unsupported items, so fully supported
details keep the MG-455 bytes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core proposal detail (MG-455), Composition time map
**Storage**: none (read only)
**Testing**: `mg_core_tests` program `summary_support_check` (`backlog.r8_243.ac01`); unchanged `core.proposal_detail`,
agentviz provenance badges and variant jobs checks
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library change in mg_core
**Constraints**: read only; text unchanged when all findings are supported; no Qt, network or provider
**Scale/Scope**: two edited files, one new check program

## Constitution Check

- Qt-free, offline core: PASS. Honest provenance (no reasoning claim; the mark compares, it does not judge): PASS.
- Stored projects replay unchanged (nothing stored): PASS. Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/proposal_detail.h   (SummaryCheck, fields on ProposalDetail)
src/orchestration/proposal_detail.cpp                 (touched-bar set, checks, text lines)
tests/core_standalone/summary_support_check.cpp       (new)
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
