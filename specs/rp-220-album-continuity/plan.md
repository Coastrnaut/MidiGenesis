# Implementation Plan: Album continuity (RP-220)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md`, holding the
cross-track measures A1-A6 and H1 (origin, declared field, realised field, rule, planted-pass and planted-fail fixture
case), the labels, the fixture-first rule, the album-output rule and an empty report. The research lead commits it; the
sha goes in the report before the first row. The run is later: after T6, MG-1161 fixtures, and (for H1) E32's report.
The planted fixture cases are listed for engineering in `handoff.md`.

## Technical Context

**Language/Version**: none (Markdown)
**Primary Dependencies**: steer.md 844e3741f §8 item 11; steer.md 93335f23b row 61 (IDEA-24); steer12-6 §1 rows 23, 61
and §5 item 12; experiments-r6.md E31, E32 (read only); alloc-eng.md MG-1161 (B12)
**Storage**: Markdown in the repository
**Testing**: quickstart greps
**Constraints**: outcome blind; holdout pruned; 0 USD; no build, token, binary run, provider call or commit; no edit to
frozen or registered files (experiments-r6.md is read only)
**Scale/Scope**: 7 measures x 2 fixture cases = 14 planted cases; album outputs only from the lead's list

## Constitution Check

| Principle | Check |
|---|---|
| II | Offline; released binaries realise fixtures. Pass |
| IV | Measures read realised MIDI facts against declared constraints. Pass |
| V | Fixture check before any album row; protocol committed first. Pass |
| VI | Declared constraints only; no coherence or quality claim. Pass |
| VII | Synthetic fixtures; no copied music. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-220-album-continuity/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md   # protocol now; report at run
```

**Structure Decision**: beside the other after-T6 protocols.

## Complexity Tracking

None.
