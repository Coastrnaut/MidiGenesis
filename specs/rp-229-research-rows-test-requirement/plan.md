# Implementation Plan: Research rows of the test-to-requirement mapping file (RP-229)

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now: specification only; no outputs are made while the feature is parked. After unparking: one mapping row for every research-derived requirement (claims C01 to C20, registered endpoints, metric guards) in engineering's versioned mapping file, planted missing and stale cases, and an independent check of every tenth row.

## Technical Context

**Language/Version**: none (Markdown files written by hand; no scripts committed)
**Primary Dependencies**: MG-1174 mapping file format and read-only adapter (backlog B20); the paper's claim register; RP-173 traceability
**Storage**: `docs/lab/research-review-audit/rp-229/` (created only after unparking)
**Testing**: quickstart.md checks, read by eye or recounted by the method written in each output
**Project Type**: research input to the parked documentation system (doc-only)
**Performance Goals**: none
**Constraints**: parked until rc.2 and Wave 0; no build, CTest, docs tool install or run, provider call or money; no
edit to engineering files; never deleted or archived in a documentation restructure
**Scale/Scope**: about 20 claims plus endpoints and guards; a few dozen rows

## Constitution Check

| Principle | Check |
|---|---|
| I, II (native toolchains; offline, deterministic core) | No build or binary; no network. Pass |
| III, VII (safe optional integrations; provenance and privacy) | No provider call; 0 USD; no private material. Pass |
| V, VI (evidence-backed delivery; no unsupported claims) | Each output has quickstart checks; every row cites a source. Pass |
| Python rule (CLAUDE.md, docs exception parked) | No Python added; the docs environment is engineering's and parked. Pass |
| Spec Kit (one home for spec files) | Nothing copied out of specs/. Pass |
| Workflow (research does not implement) | Outputs are research documents; product changes stay with engineering. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-229-research-rows-test-requirement/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-229/   (after unparking) requirements.md (research-derived requirement list), the research rows inside MG-1174's mapping file, check.md (independent 10% check)
```

## Complexity Tracking

None.
