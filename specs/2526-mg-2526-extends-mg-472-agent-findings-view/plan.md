# Implementation Plan: Findings navigation linked to an immutable revision (MG-2526)

**Branch**: `feat/r7-g131-roles` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2526-mg-2526-extends-mg-472-agent-findings-view/spec.md`

## Summary

The MG-472 findings view records the head revision (id and token) it resolved its targets on, each target carries the
revision id, `resolveFindingAt` resolves one finding against any saved revision (never the head), and
`findingsViewStale` compares the view's token with the branch head. Text, ordering and records are unchanged. One
Qt-free check program with a planted head-based resolver.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_core only (orchestration, workspace)

**Storage**: none written; reads saved revisions

**Testing**: CTest; program `findings_revision_link_check` (modes link, planted) in `mg_core_tests`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 30 s

**Constraints**: finding and view text byte-identical; the batch J findings code (MG-2243, MG-2705) is kept as is

**Scale/Scope**: 3 fields, 2 functions, 1 check program, 2 tests

## Constitution Check

- II Offline deterministic core: offline, Qt-free, stores nothing. PASS.
- Preserve historical outputs: text unchanged (checked against the view text before and after). PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2526-mg-2526-extends-mg-472-agent-findings-view/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/revision-link.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/agent_findings.h   # fields and two functions
src/orchestration/agent_findings.cpp                 # fill revision/token; resolveFindingAt; findingsViewStale
tests/core_standalone/findings_revision_link_check.cpp  # new check (link, planted)
tests/agent_insight.cmake                            # registers backlog.mg_2526.ac01_revision_link, _planted
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # two rows
```

**Structure Decision**: beside the MG-472 view; no GUI change.

## Complexity Tracking

None.
