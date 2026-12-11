# Implementation Plan: Local Qwen and formats (RP-219)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md`, holding
the format list (MGL, ABC, JSON), the four cells (MGL ordinary = N4 feasibility, MGL constrained, ABC ordinary, JSON
ordinary), prompt-id and seed slots (12 DEV prompts x seeds 11, 12), fixed settings, log fields, outcome definitions,
the two declared contrasts with their summaries, and an empty report. The research lead commits it; the sha goes into
the report before the first call. The run is later: after T6, on released bin-root binaries, loopback LM Studio only.

## Technical Context

**Language/Version**: none (Markdown)
**Primary Dependencies**: steer.md 844e3741f §8 item 10; steer.md 3294afcef IDEA-23 and row 62; steer12-6 §1 rows 35,
60+62; released binaries' local-provider command (to be named at release); LM Studio with `qwen/qwen3.8-27b`
**Storage**: Markdown; logs at run time under the gitignored `out/` (paths and hashes only committed)
**Testing**: quickstart greps
**Constraints**: outcome blind; holdout pruned; loopback only; 0 USD; no build, token, install or download; no commit;
no edit to frozen or registered files
**Scale/Scope**: 4 cells x 24 calls = 96 local calls at run time

## Constitution Check

| Principle | Check |
|---|---|
| I | Released Windows binaries; no build. Pass |
| II | Loopback HTTP to a local model only; no remote fallback. Pass |
| III | Local provider is an optional integration, used as shipped. Pass |
| V | Protocol committed before the run; one log per format. Pass |
| VI | Admission only; no quality claim; `not_run` stated where no converter exists. Pass |
| Scope | No training or fine-tuning; prompting only. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-219-local-qwen-formats/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md   # protocol now; report at run
```

**Structure Decision**: beside the other after-T6 protocols.

## Complexity Tracking

None.
