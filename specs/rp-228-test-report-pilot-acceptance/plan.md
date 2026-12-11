# Implementation Plan: Test-report pilot acceptance (RP-228)

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now: specification only; no outputs are made while the feature is parked. After unparking: a criteria list in plain English, at least six planted result files (three compatible, three incompatible) committed before engineering's pilot in MG-1174, and an independent review verdict on the pilot.

## Technical Context

**Language/Version**: none (Markdown files written by hand; no scripts committed)
**Primary Dependencies**: MG-1174 pilot (backlog B19) on the locked docs environment (B18); the test runner's existing result file format
**Storage**: `docs/lab/research-review-audit/rp-228/` (created only after unparking)
**Testing**: quickstart.md checks, read by eye or recounted by the method written in each output
**Project Type**: research input to the parked documentation system (doc-only)
**Performance Goals**: none
**Constraints**: parked until rc.2 and Wave 0; no build, CTest, docs tool install or run, provider call or money; no
edit to engineering files; never deleted or archived in a documentation restructure
**Scale/Scope**: about 10 criteria, at least 6 fixtures, one verdict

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
specs/rp-228-test-report-pilot-acceptance/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-228/   (after unparking) criteria.md (criteria rows), fixtures/ (planted result files, made up), verdict.md (review)
```

## Complexity Tracking

None.
