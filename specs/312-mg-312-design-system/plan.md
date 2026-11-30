# Implementation Plan: MG-312 Design system

**Branch**: `worktree-agent-ac0778c3a71955abc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Define design tokens in `docs/round3/design/tokens.json` (typography, spacing, sizes, radii, focus, motion, colour
tokens for light/dark/high-contrast, declared contrast pairs, 12-colour track palettes, status tokens, icon inventory,
Qt palette role mapping, Windows system-colour mapping for high contrast). A standard-library checker computes WCAG
2.2 contrast for every pair, Machado-simulated CIELAB separation for the track palettes, validates schema, icons
(original SVG rules) and the freshness of the generated contrast table in design-system.md. A negative self-test
seeds each defect class.

## Technical Context

**Language/Version**: Python 3.10+ standard library.

**Primary Dependencies**: none; contrast and colour maths reimplemented from the cited formulas (S388, S391).

**Storage**: docs/round3/design/{tokens.json, design-system.md, icons/*.svg}.

**Testing**: CTest `design.tokens`, `design.tokens_negative` (Release and core-only).

**Target Platform**: tokens consumed later by Qt 6.5+ (QPalette roles; Accent role optional since 6.6, S392).

**Project Type**: design artifacts and checker.

**Performance Goals**: check under 2 s.

**Constraints**: original values and icons; no fonts bundled (system UI font family, S394); no GUI change.

**Scale/Scope**: 3 themes x ~28 colour tokens, ~40 pairs per theme, 12 palette colours x 2, 10 status tokens, ~16 icons.

## Constitution Check

| Principle | Status |
|---|---|
| I/II | Pass: no build/core change; tokens are data for a later Qt feature. |
| V | Pass: red-phase log; negative self-test; independent formula implementation. |
| VI | Pass: ratios computed, not asserted; no conformance claim; CVD simulation labelled heuristic. |
| VII | Pass: original palette values (own search) and original icon paths; sources S388..S395 registered. |

Post-design re-check: pass.

## Project Structure

```text
docs/round3/design/tokens.json
docs/round3/design/design-system.md        # rules + generated contrast/palette tables
docs/round3/design/icons/*.svg             # original 16 px icons
docs/round3/research/design-system.md      # research notes
scripts/design_tokens.py                   # check | report (writes generated tables)
tests/scripts/test_design_tokens.py        # negative self-test
tests/round3_ux.cmake                      # + design.tokens, design.tokens_negative
```

## Complexity Tracking

No violations.
