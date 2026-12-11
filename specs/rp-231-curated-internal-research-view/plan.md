# Implementation Plan: Curated internal research view for the manual (RP-231)

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now: specification only; no outputs are made while the feature is parked. After unparking: a link list and views pointing at research-owned originals (nothing moved or copied), a public allowlist draft with no private or sealed paths, and the DOCMOD-15 amendment text for the owner.

## Technical Context

**Language/Version**: none (Markdown files written by hand; no scripts committed)
**Primary Dependencies**: RP-189 ownership inventory; MG-1171..1173 locked docs environment and docs CI (backlog B18); MG-1175 read-only ledger views (B21); MG-1182
**Storage**: `docs/lab/research-review-audit/rp-231/` (created only after unparking)
**Testing**: quickstart.md checks, read by eye or recounted by the method written in each output
**Project Type**: research input to the parked documentation system (doc-only)
**Performance Goals**: none
**Constraints**: parked until rc.2 and Wave 0; no build, CTest, docs tool install or run, provider call or money; no
edit to engineering files; never deleted or archived in a documentation restructure
**Scale/Scope**: tens of links; one allowlist draft; one amendment text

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
specs/rp-231-curated-internal-research-view/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-231/   (after unparking) links.md (link rows), allowlist-draft.md, docmod-15-amendment.md
```

## Complexity Tracking

None.
