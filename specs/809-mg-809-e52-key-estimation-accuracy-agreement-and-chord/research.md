# Research: MG-809 (E52)

## R1 Product input per passage
- Decision: `studio theory key --input <passage>.mgl` when the label lists an MGL file (K1-K5 and contradictions; the
  MGL carries the chord map and roles, BASS for the bass voice), else the fixture SMF (K6 controls: durations MGL
  cannot express). Measured 2026-12-06 on the slot build: key-k1-b4-k00maj-v0.mgl notes_only gives C major
  (r 0.9696); key-k6-b4-k00pen-v0.mid gives C major (r 0.7557).
- Rationale: the MG-757 command reads songs only; both inputs import.

## R2 Correctness
- Decision: theory definitions section 12: correct when the key is in `acceptable`; tied results are correct when any
  tied key is acceptable; null correct only when `acceptable` is empty. K4 also tonic-only against the construction
  tonic (clarification Q1).

## R3 Albrecht-Shanahan
- Decision: probe the `as` profile on the first passage; `key.unknown_option` (exit 2) marks the estimator refused
  (MG-876) and it is not called again.
- Alternatives: computing AS in Python (rejected: the product must be reached only through the CLI, and the values
  are unverified).

## R4 Statistics before MG-721
- Decision: exact binomial tail and multi-category Cohen's kappa computed locally; Wilson, McNemar and the cluster
  bootstrap from stats.py. Compared with MG-721 at the run of record.

## R5 Fixture materialisation
- Decision: for the test split, build only items whose kind is `key` or `contradiction` with `validity.make_item`
  (plan order, same seeds as `generate`) and check each `key/*` and `contradiction/*` group against
  manifest["test"]["groups"]; tests use the committed dev split.
- Rationale: identical bytes to `generate` (items are independent), without building the rule passages.

## R6 Contradiction count
- Finding: the frozen fixtures hold 576 contradiction cases (4 cases x 3 lengths x 24 keys x 2 variants: step,
  relative, parallel, fifth); the entry says 720 at fifth, relative and tritone distance. The analysis uses the frozen
  fixtures and reports the mismatch to research (no entry edit).
