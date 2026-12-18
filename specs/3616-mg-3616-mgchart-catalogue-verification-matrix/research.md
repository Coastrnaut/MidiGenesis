# Research: MG-3616

## R1 Determinism checks
- Decision: forward, reverse and four-thread runs on the fixture input, all compared by output fingerprint.
- Rationale: reverse order exposes state left by a previous strategy; threads expose shared mutable state.
- Alternatives: random order (rejected: not reproducible).

## R2 Edge contexts
- Decision: eleven fixed synthetic contexts (meters, chord shapes, one bar, register extremes).
- Rationale: they cover the defect classes found by F05; fixed list keeps the file deterministic.

## R3 Exceptions
- Decision: a committed list with kinds throws, output, skipped, source-only; a declared exception that no longer
  reproduces fails until removed.
- Rationale: makes every known defect visible and forces removal with the fix.

## R4 Status and scope (clarification 2026-12-17)
- Decision: per-entry `status` (verified, verified with gaps, not executed) and top-level `scope` text; schema version
  stays 1 because only fields are added.
- Alternatives: a separate summary file (rejected: second file to keep fresh).
