# Research: MG-3683

- Decision: per-term band scoring scaled by IQR. Rationale: research Q46 steps 2-3 (median target, IQR tolerance,
  robust scaling). Alternatives: z-scores (mean/SD; not robust to the few extreme titles), raw values with targets
  (v1 rule; a single point target penalises typical spread).
- Decision: type-7 quantiles. Rationale: the most common definition, unique, easy to check by hand.
- Decision: split by sha256("<seed>:<title>") order. Rationale: depends only on seed and names, portable, recomputable
  by research in any language; no RNG library differences across platforms.
- Decision: scale floor 0.01. Rationale: avoids division by zero for near-constant terms; small enough not to move a
  normal term (industrial IQRs measured on the dev fixtures are above 0.05).
- Decision: FORMAT.md (industrial/cli/FORMAT.md) states syntax only (tempo, metre, lane codes), no style value for any
  scored term, so every target is typicality. Its sha256 is recorded in the profile.
- Decision: no R2 or pilot exclusion in the first run (none named); `--exclude` lets research rerun.
- Decision: full5 is the primary kit for any sound or range judgment (research, 18 Dec); the CHART terms calibrated
  here use no kit map, so the calibration records the keymap id it would use (kit.keymap.industrial-full5) for
  provenance only.
