# Research: MG-726 grammar fuzz

- Decision: derive from the MG-724 table (the published grammar) rather than a second grammar copy. Rationale: one
  source of truth; coverage is measured against what is published. Alternatives: hand-written generators per statement
  (drift risk).
- Decision: Purdom-style coverage by least-visited branch first (Purdom 1972) with seeded ties; uniform choice as the
  ablation (E49). Rationale: reaches every branch k times in few cases. Alternative: exhaustive enumeration (explodes).
- Decision: grammar-level mutations with expected labels (Hanford 1970 syntax-directed generation; Godefroid, Kiezun &
  Levin 2008 grammar-based whitebox fuzzing; Aschermann et al. 2019 Nautilus). Rationale: the expectation of each
  mutant is known by construction, so diagnostic quality is checkable. Alternative: byte mutation only (MG-166, kept).
- Decision: reuse MG-166 `checkInput` as the bounded-failure oracle; add a diagnostic pass for labels and stability.
  Rationale: one definition of bounded failure.
- Decision: timings outside the deterministic report. Rationale: "same seed gives byte-identical reports" and "per-case
  time is recorded" both hold only when wall-clock data is kept apart.
- Decision: the planted fault is an options hook called in the guarded parse stage, not a change to the parser.
  Rationale: the shipping parser stays untouched; only tests set the hook.
- Limitations: plausibility is per slot, not a full semantic model; semantic and lint diagnostics on valid cases are
  counted, not failures.
