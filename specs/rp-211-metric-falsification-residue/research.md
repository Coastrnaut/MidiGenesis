# Research: RP-211

## D1. Residue scope

- Decision: the 21 directly named registry metrics (rev12 §8.2/§8.7) minus the 2 with E64 planted directional
  contrasts (harmony.scale_alignment; rhythm.meter_coherence) = 19. E41 (invariance relations) and E04 (detectors) give
  no directional construct contrast, so they remove none. MG-1103/1104 composite controls and the MG-1106 port are
  composite-level, not per-metric directional contrasts, so they remove none.
- Rationale: OPP-08 §4 limits to metrics the product shows or the studies report; steer12-6 row 10 narrows to the
  E04/E41/E64 residue.
- Alternatives: all 124 (rejected, OPP-08 §3); only the 7 C_F members (too narrow; leaves manuscript-named metrics).

## D2. Falsification rule

- Decision: one planted pair per metric with a construct direction known by construction; move > 1e-9 the expected
  way = holds on this case; else falsified; unknown = undefined.
- Rationale: one case cannot validate a metric but can falsify it (OPP-08).

## D3. Material

- Decision: new short MGL dev fixtures (4-16 bars) written by research, one base per metric family where possible.
- Alternatives: R6-004 songs (rejected: used by E41/E64; avoid repeating frozen designs), RC1 outputs (rejected:
  outcome-blind).

## D4. Scoring

- Decision: released bin-root `studio analyze --all --mgl <file> --seeds 1 --json` (exact flags confirmed from the
  released catalog at T6), twice per file; A and B identical command.
