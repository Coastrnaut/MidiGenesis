# Data model: RP-162 Round 6 experiment preregistration

- **Feature (R6-NNN)**: id, name, phase, predecessors, slug, spec_path, scope, acceptance, pending defaults
  (state pending, attempts 0, checks/evidence/notes empty, real_validation not_applicable or pending, next_action);
  proposal-only: speckit_prompts, paper_claims (CXX-RN list), theme (T0..T14), experiments (E-NN list),
  evidence_expected, files (areas), kind (build | experiment | research-only), cost (offline | local-model | capped).
- **Experiment (E-NN)**: id, title, RQ, claims, features, design, units and n with power reasoning, primary metric,
  secondaries, analysis, stopping, exclusions, seeds and pinning, cost, falsifier, back-to-paper (support/null/contrary).
- **Theme (T0..T14)**: id, title, claims, hypothesis, falsifier, baselines/ablations, cost, features, experiments.
- **Batch**: index, features (<= 6 build plus <= 2 research-only), disjoint file areas, predecessors in earlier batches.
