# Research: MG-982 entry-test conversion (e34, e35, e36, e41, e46, e65)

Inherited unchanged from MG-980 research.md: R1 (one CTest name, residual as a subprocess step), R2 (OK-line rule and
the declared FAIL expression), R3 (fixture layout and `MANIFEST.json`), R4 (overridable sets become override files), R5
(internal calls: a surviving surface or residual; "residual until removal"), R9 (`@HOLDOUT@` token). All decisions are
reversible lead defaults of 2026-12-07.

## R17 Route-stage catalog cases

- Decision: the old `catalog=`/`commands=False`/`create=False` planted catalogs become planted run folders whose
  recorded `studio --help --json` lacks the command; the program calls `entry analyze --stage route` and checks
  `{next: "analyze"}` with the old reason, then `--stage full` for the old not_run/not_estimable record. E35's route case
  is an audit with a non-zero exit or empty `result.tools`; E36, E41 and E46 also get a planted `context.configs` without
  release (route answers `analyze` before any call).
- Rationale: MG-949 contract route rules; each planted catalog stays one planted case (count unchanged).
- Alternatives: full stage only (rejected: the route answer is the registered gate the runner obeys).

## R18 E34 captures

- Decision: one S/P capture of `toolsafety inject` on its built-in planted corpus per arm (compliant, ignorant,
  screen_off), taken in test mode with a fixed clock, pinned by sha256 and registered for regeneration; the regeneration
  diff reports identical or different (first differing JSON path) only; no counts in any summary line; local copies in
  `out/` are recorded as hashes only. The plants (achieved, delivered, drop, twin drop/rename, zero corpus hash, mock off,
  failures) are edits of the capture in planted folders.
- Rationale: lead ruling E13/E34; FR-019.

## R19 E35 C37 cells

- Decision: the fuzz fixtures carry every (tool, path) cell; planted cases add an offered but unfuzzed cell (incomplete)
  and a not-offered cell (not_applicable); false-accept and falsifier figures are asserted only on fuzzed cells; the old
  fields are compared byte-for-byte with the pinned expected result. PER_TOOL and SEED come from an override file in the
  bounded dry run (the old planted-copy edit of `PER_TOOL = 200`). If C37 is not on main, E35 is parked (spec
  clarification 4).
- Rationale: C37 ruling; MG-949 describes PER_TOOL overridable and a test-only SEED.

## R20 E46 slope and overrides

- Decision: planted 35-cell bench reports per census (exponents 1.3/1.25, critic 1.4, zero, drop, fail, stage_failed,
  skipped cell) feed `entry analyze`; expected slopes are hand-written constants (computed once by hand from the planted
  medians, recorded in the map) and compared byte-identically, falling back to the Track B tolerance (<= 4 ULP) per named
  field. The bounded dry run's planted-copy edits (grid, iterations, warmup) become `overrides/smoke.json` (GRID,
  ITERATIONS, WARMUP).
- Rationale: lead ruling E46; spec clarification 5; MG-949 overridables.

## R21 E65 briefs and steps

- Decision: the analysis cases use a planted run folder with a two-brief cells plan (`main-01`, `main-02`) and its
  sha256 in `steps.json`; `step probe-brief` and `step cells` run on a planted root and their outputs (the retargeted
  brief differs from the D sidecar only in `hints.genre`; seed 20261203 and `--until generate` in every create call) are
  checked against the D sidecars and hand-written values. The dry run keeps the planted-copy runner run (spec
  clarification 2); the "without song create" path runs the registered entry through the runner as before.
- Rationale: BRIEFS not overridable; SIDECARS are D inputs.

## R22 Source (import) checks

- Decision: the six "no network or process module imported" AST checks and the planted-copy line-count checks read
  `analysis.py` text, not a module attribute. The import checks move to the residual file as R-source rows ("residual
  until removal"; the removal feature carries the C++ entry's include allow-list check); the line-count checks become
  `unneeded` rows where an override replaces the edit (E35, E41, E46) and stay R-source for E65.
- Rationale: T2 (no assertion dropped); 6.4 condition 3.

## R23 Estimate

- Decision: 2.50 h, no split (six entries, residuals small; E35's possible park shortens the work).
