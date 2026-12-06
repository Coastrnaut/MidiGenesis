# Research: MG-761

- Decision: patience with margin on a lexicographic objective (Prechelt 1998, doi:10.1007/3-540-49430-8_3, early
  stopping criteria). Alternative: fixed rounds only (MG-758 default), kept as the `max_iterations` rule.
- Decision: anytime record per iteration, quality against compute (Hansen and Zilberstein 1996,
  doi:10.1145/242587.242593; Horvitz and Zilberstein 2001, doi:10.1016/S0004-3702(01)00051-0).
- Decision: Chebyshev score from MG-647 `chebyshevScore` with equal weights over per-check values in 0..1.
  Alternative: composite mean (hides the worst check).
- Decision: elapsed time from the session clock (AutonomousMode::usage) for determinism.
