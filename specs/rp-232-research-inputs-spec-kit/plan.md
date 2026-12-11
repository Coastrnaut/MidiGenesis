# Implementation Plan: Research inputs to Spec Kit retirement (RP-232)

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now: specification only; no outputs are made while the feature is parked. After unparking: a pin inventory (path, commit, blob hash, reader) of every research record that needs exact files in specs/ or other gated paths; later, after X06 and the owner's retirement amendment, a PASS or BLOCK review of each retirement wave and of the catalog and resolver.

## Technical Context

**Language/Version**: none (Markdown files written by hand; no scripts committed)
**Primary Dependencies**: MG-1180 catalog and resolver; MG-1181 waves; MG-1086 amendment; X06; the registration list in tools/ledger/repath.cpp (read only)
**Storage**: `docs/lab/research-review-audit/rp-232/` (created only after unparking)
**Testing**: quickstart.md checks, read by eye or recounted by the method written in each output
**Project Type**: research input to the parked documentation system (doc-only)
**Performance Goals**: none
**Constraints**: parked until rc.2 and Wave 0; no build, CTest, docs tool install or run, provider call or money; no
edit to engineering files; never deleted or archived in a documentation restructure
**Scale/Scope**: hundreds of pins possible; one verdict per wave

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
specs/rp-232-research-inputs-spec-kit/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-232/   (after unparking) pins.md (pin rows and method in words), wave-reviews.md (one verdict per wave)
```

## Complexity Tracking

None.
