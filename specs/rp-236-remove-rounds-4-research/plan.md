# Implementation Plan: Remove rounds 4: research's CLAUDE.md section (RP-236)

**Feature directory**: `specs/rp-236-remove-rounds-4-research` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Write one new file, `docs/lab/research-review-audit/rp-236/proposed-research-section.md`, holding the full proposed
text of CLAUDE.md's research section without live planning uses of a round word and without a typed pattern, a change
table, a list of kept historical names, a draft commit message and an apply check list. CLAUDE.md is not edited.

## Technical Context

**Language/Version**: Markdown only; no code. **Dependencies**: CLAUDE.md at the research/paper commit (read only),
RP-233 terms list (`docs/lab/research-review-audit/rp-233/terms.txt`). **Testing**: reading checks in quickstart.md.
**Constraints**: no build, token, ctest or money; no edit of CLAUDE.md or any existing file; no commit.
**Scale**: one section of about 42 lines and 670 words.

## Constitution Check

- Research does not implement product changes: pass (docs only, new file).
- CLAUDE.md section ownership: pass (the research lead applies the edit to its own section in a commit touching
  CLAUDE.md alone; the lead session confirms per the CLAUDE.md change rule).
- No AI attribution, no copied material: pass.
- Plain English, no regex: pass (FR-005).

## Project Structure

```text
specs/rp-236-remove-rounds-4-research/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-236/   proposed-research-section.md (new)
```

## Phases

- Phase 0: research.md (decisions D1-D4).
- Phase 1: data-model.md, quickstart.md. No contracts (no interface).
- Post-design constitution check: unchanged, pass.
