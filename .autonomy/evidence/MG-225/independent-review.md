# MG-225 independent review record

**Reviewer**: a separate Claude reviewer agent (read-only; did not author the code). This is an agent
code review, **not** a human review and not a listening evaluation.
**Scope**: `include/midigenesis/generators/melodic_expectation.h`, `src/generators/melodic_expectation.cpp`,
`tests/unit/test_melodic_expectation.cpp`, spec `specs/225-mg-225-melodic-expectation/spec.md`.
**Date**: 2026-11-30.

## Reviewer summary (condensed)

- No blockers. The score matches the spec formula term for term; all hand-computed references re-derived correctly.
- Originality: weights 0.4/0.25/0.2/0.15, proximity floor 1-|i|/12, RR/ID windows of 2 semitones and the 6-semitone large threshold are not Schellenberg (1997) or Krumhansl regression coefficients; they appear to be original round-number choices. No proprietary engine or melody found. Provenance text is honest.
- Determinism/safety: loops bounded; no divide-by-zero; RNG draws fixed per slot.

## Findings and disposition

| # | Severity | Finding | Disposition |
|---|---|---|---|
| 1 | SHOULD-FIX | Controlled surprise could silently place fewer than k surprises (prepare shortage, replan drop/duplicate) | Fixed: post-generation `verify` hook returns `expect.infeasible` unless every phrase of >= 6 notes holds exactly k notes below 0.35 |
| 2 | SHOULD-FIX | Close fallback `ok = pool` could create an uncompensated leap (leap variant) or drop the focal note (arch) | Fixed: close-reachability rule (approach pitch reachable in steps <= 4 semitones), final-phrase focal clamp to len-3, and `verify` hooks for leap compensation and unique focal note |
| 3 | SHOULD-FIX | Leap compensation did not guarantee >= 2 leaps | Fixed: `verify` fails with `expect.infeasible` when fewer than two compensated leaps fit |
| 4 | SHOULD-FIX | Tests never varied `focal_position` or `window`; arch position check loose | Fixed: `parametersSteerRules` test varies both (focal within 0.2 of the parameter; trigram uniqueness within window 8) and checks the no-three-repeats rule |
| 5 | NOTE | FR-006 says "never" but the code uses a window | Fixed in spec: FR-006 now states "within the `window` parameter (default 32 notes)" |
| 6 | NOTE | Monotonicity test only checks the proximity component; `kRealizationMean` 0.77 is calibrated from output | Accepted: test comment narrowed to proximity; 0.77 is documented in the spec as a measured target of the variant (signature), not a per-note rule |
| 7 | NOTE | No guard for fewer than two slots; empty beat grid returned empty success | Fixed: `expect.infeasible` when the span holds fewer than two notes |
| 8 | NOTE (originality) | No published coefficients, proprietary engine or melody found | Recorded |

All fixes were verified by rebuilding and re-running `test_melodic_expectation` (11/11) and the full presets (see `notes.txt`).
