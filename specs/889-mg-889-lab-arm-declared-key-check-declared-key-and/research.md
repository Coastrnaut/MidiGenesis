# Research: MG-889

- Decision: compute the report inside runArm on the realised Composition. Rationale: the arm already holds the
  composition and the constraint set; no SMF round trip. Alternative: re-import the SMF in the CLI; rejected (an extra
  conversion that could hide or add differences).
- Decision: estimator = estimateKeyWith with KeyMode::NotesOnly and default profile (kk) and input (duration).
  Rationale: the same settings `studio adherence` uses for KeyEvidence::NotesOnly (src/analysis/analysis.cpp maps the
  evidence to KeyMode::NotesOnly with default options), so the report explains the adherence miss E57 saw.
- Decision: duration-weighted histogram over pitched tracks. Rationale: matches the estimator's default input and drum
  exclusion; lets (b) be seen directly (a minor-mode histogram with a major estimate).
- Preliminary evidence (scratch run before this feature, tempo hint 60): every arm's constraint set says D minor; A0's
  histogram is about D 45.6, A 43.7, F 2.4, F# 0 and the shipped estimator still says D major (points at (b) for A0);
  A1 and A2 show F# about 7.4 % (A2 has no refinement), pointing at the plan-to-MGL realisation rather than
  refinement. To be confirmed with the real hints (tempo 66, genre ambient) in trace.md.
- T001 finding: `studio adherence` (KeyEvidence::NotesOnly) calls the estimator through the `estimateKey` wrapper
  (src/analysis/analysis.cpp), which uses KeyMode::NotesOnly with default options and returns the result's
  `legacy_key`. The report therefore carries the full canonical result (`key`, `legacy_key`, runner-up, margin);
  agreement is computed against the canonical `key`, and the trace reads `legacy_key` too where the two differ.
