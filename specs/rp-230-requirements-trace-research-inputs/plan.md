# Implementation Plan: Requirements trace, research inputs (RP-230)

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now: specification only; no outputs are made while the feature is parked. After unparking: sourced input rows (needs, limits, obligations) for engineering's stakeholder and system layers (MG-1176, MG-1177), one disposition per research obligation, research's share of the loss audit on every MG-1181 wave, and a non-writer review.

## Technical Context

**Language/Version**: none (Markdown files written by hand; no scripts committed)
**Primary Dependencies**: MG-1176 and MG-1177 layer formats (backlog B22); MG-1181 retirement waves; research-owned records in docs/lab
**Storage**: `docs/lab/research-review-audit/rp-230/` (created only after unparking)
**Testing**: quickstart.md checks, read by eye or recounted by the method written in each output
**Project Type**: research input to the parked documentation system (doc-only)
**Performance Goals**: none
**Constraints**: parked until rc.2 and Wave 0; no build, CTest, docs tool install or run, provider call or money; no
edit to engineering files; never deleted or archived in a documentation restructure
**Scale/Scope**: tens of obligations; one audit per wave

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
specs/rp-230-requirements-trace-research-inputs/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-230/   (after unparking) inputs.md (input rows), dispositions.md (one per obligation), wave-audits.md (one section per wave), review.md (non-writer verdict)
```

## Complexity Tracking

None.
