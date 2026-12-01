# Implementation Plan: MG-577 Developer architecture guide

**Branch**: `577-mg-577-developer-architecture-guide` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Write `docs/guides/developer-architecture.md`: layers and the one authority (workspace service, store port, writer
queue, read models, commit path), command bus (shared workspace command contract, studio command dispatcher), state
graphs (revision graph, task DAG and session lifecycle, coordinator staging), render backends (draw list, raster and
accelerated backends, selection and fallback, render cache, async jobs), extension contracts (MCP tool registry, role
tools, song-workspace tools, provider factory, worker extensions and sandbox), a dependency-rules table equal to
`docs/architecture/dependency-rules.json`, an ADR index of every ADR file, and source facts. Add a
`developer-architecture` entry to `scripts/guide_facts_check.py` with rules `dependency` and `adr-index` and their
self-test mutations; CTest `docs.guide_developer_architecture`; link from `docs/architecture/boundaries.md`.

## Technical Context

**Language/Version**: Markdown, Python 3.10+ standard library.
**Testing**: `docs.guide_developer_architecture`, `docs.guide_facts_negative`; regression `governance.architecture`,
`governance.edit_paths` (unchanged inputs).
**Constraints**: no product code, no new rule or ADR; offline; no external sources.
**Scale/Scope**: one guide (~250 lines), 20 dependency rules, 9 ADRs, ~35 facts.

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II / III Modular core | pass | Guide documents the Qt-free core rule and its two enforcing rules plus the core-only preset. |
| V Test-first | pass | Red: checker without the guide entry (exit 2). |
| Studio 2.0 single authority | pass | Guide names the service as the only writer and its enforcement. |

Post-design: pass.

## Project Structure

```text
docs/guides/developer-architecture.md   # new
docs/architecture/boundaries.md         # one link line
scripts/guide_facts_check.py            # developer-architecture entry + dependency / adr-index rules
tests/round3_guides.cmake               # docs.guide_developer_architecture
.autonomy/evidence/MG-577/
```

## Phase 0/1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/architecture-guide-rules.md](contracts/architecture-guide-rules.md),
[quickstart.md](quickstart.md).

## Complexity Tracking

None.
