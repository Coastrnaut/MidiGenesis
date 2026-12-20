# Implementation Plan: A shared motif needs the same rhythm and the same intervals (MG-2045)

**Branch**: `feat/w1-metrics-research` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2045-mg-2045-evaluation-melody-and-motif-system-guard/spec.md`

## Summary

A Qt-free analysis function lists the 4-note figures that two or more pitched parts share: same onset offsets, same
durations and the same interval sequence (a transposed copy counts; a rhythm-only match does not). MCP `score.motifs`
and the CLI `studio melody motifs --json` return the list under `shared`. A test-only option skips the pitch step so the
planted test can show that the step is what keeps rhythm-only matches out. No metric reads the list (readers listed in
the spec), so no metric is versioned.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (analysis); mg_mcp for the tool; the studio CLI for the command

**Storage**: N/A

**Testing**: CTest `backlog.cap_0461.ac01_require_pitch_match_shared_motif` (mg_core_tests `research_metrics_check
shared_motif`), `mcp.score_motifs_shared` (MCP tool over a workspace fixture: `shared` equals the core list); guards
`core.metrics_identity_w1`, the MCP and CLI suites touched (`mcp.`, `cli.studio`), the tools catalog pin
(`tests/fixtures/mcp/interop/tools.catalog.txt`, regenerated for `score.motifs`)

**Target Platform**: Windows x64 of record; Linux, macOS development

**Project Type**: library + MCP tool + CLI

**Performance Goals**: windows per part n - 3; hashing by key: O(total notes log notes)

**Constraints**: read-only, deterministic, bounded (64 entries), Qt-free core; existing output keys unchanged

**Scale/Scope**: one header, one source, two output additions, two tests, the tool catalog pin line

## Constitution Check

- I-III: C++; pure function; new analysis module, the tool and the command call it. Pass.
- IV: planted rhythm-only and transposed pairs; planted skipped-step failure. Pass.
- V: core + MCP tests; MCP/CLI suites as touched areas. Pass.
- VI: a description of the notes, not a judgement. Pass.
- VII: original implementation. Pass.
- MCP safety (read-only tool, bounded output, no paths): unchanged side effect class `ReadOnly`. Pass.

Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/2045-mg-2045-evaluation-melody-and-motif-system-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/shared-motifs.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/shared_motifs.h   # SharedMotif, findSharedMotifs(c, options), sharedMotifsJson
src/analysis/shared_motifs.cpp
src/mcp/tools/inspection_tools.cpp             # score.motifs: `shared`, `shared_truncated`; output schema
src/cli/studio/studio_song_measure.cpp         # melody motifs: `shared`; output schema
tests/analysis/research_metrics_check.cpp      # case shared_motif
tests/core_standalone/score_motifs_shared_mcp_check.cpp, tests/cli/CMakeLists.txt
tests/fixtures/mcp/interop/tools.catalog.txt   # score.motifs schema digest line
```

**Structure Decision**: existing layout; new public analysis header because two front ends call it.

## Complexity Tracking

None.
