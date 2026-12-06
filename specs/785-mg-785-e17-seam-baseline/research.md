# Research: E17 seam baseline (MG-785)

## R1 Studio route (adapter)

- Decision: one function `studio_route(catalog)` finds the MG-891 route in the `midigenesis_ws --help` catalog:
  `studio snapshot` with `--engine-mode` and `--out` (realisation) and `studio analyze` with `--all` and `--engine-mode`
  returning a structured `seams` block. If either is missing the analysis returns `not_estimable`
  (`studio_route_missing`) before realising anything. Unhumanised realisation is requested with the options the route
  catalogues (`--humanize off`, `--groove 0`); the envelope's `realisation` block must assert them back.
- Rationale: the lead approved targeting MG-891 through one isolated function so the run of record only re-checks it.
- Alternatives: calling `midigenesis analyze FILE --all` (not a studio CLI program; refused by `ctx.studio`).

## R2 Outcome and single primary p

- Decision: support = `p_raw < 0.05 and hl > 0` with definability and `sep/1` passing; contrary = `hl < 0` and the 95%
  CI upper limit < 0; null otherwise; definability confound gives null with reason. Holm runs once in R6-090.
- Rationale: freeze.result_p_problems refuses a second primary p and any adjusted key.
- Alternatives: lower-tail Wilcoxon p for contrary (rejected: second primary p).

## R3 Secondaries and multiplicity

- Decision: secondaries are `secondaries[i]` with ids `E17.secondary.<metric>` and a raw two-sided exact Wilcoxon
  `p_raw`; the non-inferiority rows `E17.secondary.noninferiority.<metric>` carry the TOST p as `p_raw` (other TOST
  p fields dropped; equivalent/different booleans kept). The M6 family text names Holm within the entry; the multiplicity
  registry's `E17:exploratory` family says BH. The runner adjusts nothing, so the result records the family note and
  this divergence for R6-090 (reported to the lead; registry unchanged here).
- Within-section metrics: every non-`seam.` registry metric in the `studio analyze --all` `metrics` block with a
  normalised value, seed-meaned per song; margin 0.05 (reversible lead decision).

## R4 Signed density step

- Decision: computed from the realised SMF with the frozen contract's definition of a and b (onsets of all tracks with
  duration > 0 in the bar holding B - 1 and in the bar holding B, per quarter note of that bar), signed = a - b, absolute =
  |a - b|, in notes per beat; cross-checked against the report's `seam.density_step` (|a - b| / max(a, b)) to 1e-9, a
  mismatch voids that boundary's density values and is listed.
- Rationale: the frozen report gives only the relative absolute value; M6 asks for signed and absolute in notes per beat.

## R5 MG-766-off equality

- Decision: if the catalog offers an engine mode with the transition family off (e.g. `boundary-melody`), snapshot the
  boundary-aware arm with it too and compare SMF sha256; otherwise use the boundary-aware realisation's `transition.*`
  rule counts (all 0 means no MG-766 change) and record an adapter note. Differences list the song; its density step is
  by_construction.

## R6 sep/1 detection

- Decision: the cadence scope block's `voice_separation` (or `cadence_scope_flags` containing `sep/1`) marks the step;
  absent = missing; with polyphonic songs present and no `sep/1` the outcome is `not_estimable` (`sep1_missing`) with
  monophonic and polyphonic strata as labelled diagnostics (no p in them).

## R7 Exploratory variant set

- Decision: folder `docs/lab/round6/e17-transition-variants/` under the run root (`VARIANT_DIR`; the test plants it in
  its own root); the set hash is sha256 of the exact `manifest.sha256` bytes (the folder's .gitattributes marks it
  `-text`, so the bytes are the same on every checkout), compared with
  aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c; each listed plan's sha256 (exact bytes) must match
  its line. Missing folder: `not_run`; mismatch: `refused` with the reason; the primary is unaffected.
