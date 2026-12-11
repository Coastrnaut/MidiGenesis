# Research: RP-212

## D1. Runner path
- Decision: path A (released offline S5a critic command for local:qwen) if released by T6; else path B (research
  script sends the frozen S5a prompt to LM Studio on 127.0.0.1), fixed by a dated amendment before any send.
- Rationale: the studio CLI refuses local:qwen (studio.provider.unavailable_in_cli); `critique run --critic role`
  runs on mock or replay only; `critique counterfactual` has no model arm; `real_validation fullsong` is a whole
  pipeline (and fullsong dry-run must never be used as a probe).
- Alternatives: real_validation fullsong (rejected: whole-song generation, not a fixed-input critique).

## D2. Flag rule at family level
- Decision: a unit is flagged when a finding cites a fact of the class's family. S5a output has fact ids and no
  locator, so E47's locator criterion is replaced by family; location is secondary only on path A.

## D3. Statistic
- Decision: Cohen's kappa over 144 units (96 positive, 48 negative), majority of 3 seeds; bootstrap over the 8 base
  songs (each base carries its 12 faulted units and 6 clean units), 10,000 reps, seed 20261210, percentile 95%.
- Rationale: one chance-corrected agreement number covering misses and false flags; Wilson rates give the per-class
  view. Facts-only baseline separates reading "!" marks from added judgement.
- Alternatives: recall alone (ignores false flags); E47's Wilcoxon vs random locator (needs locators).

## D4. Size
- Decision: 8 bases, 3 seeds (312 local sends; about 3-5 h at 27B locally). Per class 16 planted units: Wilson
  half-width up to about 0.23; stated as exploratory precision.
