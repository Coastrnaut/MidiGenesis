# Research: E63 and E57 migration (MG-936)

Shared design D1-D9 (group M1) and MG-935 R1 (in-process mg_core code) apply. Reversible lead decisions of 2026-12-07.

## R1. Attribute rule in process

- Decision: verdicts come from `labAttributeVerdicts(e63|e57, attrs, adherenceDoc)` and `attributeKeyMet` (MG-923) on
  each recorded `adherence` document; E57's extra judgements (deranged prompt, every prompt for the random baseline) call
  the same function with other attribute rows; E63's e57 check uses `attributeKeyMet` with the full tuning row.
- Proof obligation: a test runs `studio lab attributes --mode e57|e63` on dev captures and compares per attribute.
- Alternative rejected: spawning `lab attributes` per judgement (thousands of calls; changes row O10).

## R2. Shared helper file

- Decision: tools/evidence/entries/attributes_common.* holds `readRealised(adherence)` (key, tempo as float or null,
  metre; the old `realised`), `sattolo(ids, seed)` (Python `random.Random(20261203)`, `randrange(i)` from the end),
  `keyMiss(attrs, real)` (hyphenated_accidental, bare_tonic, mode, other) and the neutral plan text.
- Rationale: the old E63 imported these from E57's script; one C++ source keeps them identical.

## R3. Two-set bootstrap and normal quantile

- Decision: `mg::RandomStream(BOOT_SEED)` with `range(0, n-1)` per draw, held-out set then tuning set per resample,
  mean by stats.mean's plain loop; quantiles by `quantile7`; `NormalDist().inv_cdf` ported as CPython's
  `_normal_dist_inv_cdf` (Wichura AS241) in attributes_common, because G7a's `phiInv` is a bisection and differs in the
  last bits.
- Check: MDE value byte-identical on D inputs.

## R4. Rounding

- Decision: Python `round(x, 6)` ported exactly (correctly rounded decimal via repr round trip, as CPython's
  `float.__round__`), applied where the old scripts round (E63 primary, E57 intervals and means).

## R5. E57 random plans

- Decision: `entry step --entry E57 --step random-plans --run DIR` writes, per seed in RANDOM_SEEDS, the candidate plan
  texts for attempts 1..RANDOM_PLANS x MAX_ATTEMPTS into `steps/random-SEED-NNNN.mgl` listed with sha256 in
  `steps/random-plans.json`; the draws per attempt are those of `random_plan` (choice over TONICS, choice over sorted
  MODE_STEPS, randint ranges, section count and lengths, `random() < 0.5` then choice of the grammar's harmony sentences)
  on `random.Random("E57-random-SEED")`. Because draws never depend on studio results, candidates equal the old
  sequence; the step list copies each attempted candidate to the old temp name and stops at 30 kept.
- MODE_STEPS (corpus.py) and the grammar export (docs/mgl/grammar/mgl-1.grammar.json) are read from --root; MODE_STEPS
  keys are a constant in e57.cpp checked against corpus.py by a test (no duplicate source drift).

## R6. Holdout and recorded sources

- Decision: E63's holdout hash check, sealed lookup and unseal exclusions, and E57's missing-source check and cell
  loader stay in the step lists through corpus.py (retained until G6). Problems go to steps.json `context.problem` and
  the analysis returns the old not_estimable result.
- E57 cells: the step list writes each cell's fields (id, arm, provider, label, prompt, seed, grade, status, reason,
  plan_file) into steps.json; prompts and sidecar rows are read by the analysis from --root (tuning prompts and
  sidecar paths of corpus.py as constants).

## R7. E63 refusal exit and statuses

- Decision: steps.json `calls[]` carries per (unit, seed) step `arm` and `adherence` with status ok, excluded or
  refused and the exit code (the listing also has it); prompt units with no text attribute have no calls.

## R8. Equivalence inputs

- E63 D: the tuning prompts P001-P030 and the committed held-out prompts P031-P040 with their sidecars (non-sealed dev
  inputs named in the row), a synthetic stand-in holdout (tests/r6 standin), dev seeds; P: the old Sim cases as planted
  recorded files. Bounded oracle: the exported old script with the old bounded-test line replacements.
- E57 S/P: the old test's synthetic corpus (fixture providers `claude-fixture-model`, `local-fixture-model`) and planted
  variants; RANDOM_PLANS bounded to 2 on both sides.

## Implementation revision (2026-12-07)

- R2: the shared helper is header-only (`attributes_common.h`); no new .cpp so the M1 CMake lists stay untouched.
- R5: superseded. The random plans are drawn by the step list's `random_plan` (the old code), not by an `entry step`
  verb; the C++ reads only the attempt count and the kept plans' adherence calls.
- R6: no `--root`; steps.json carries the sidecar rows the analysis needs and `context.root` as a path relative to the
  run folder. The holdout check and sealed lookup stay in the step list; sealed briefs are passed by id and attributes.
- R7: steps.json lists call numbers (`arm_call`, `adherence`); the C++ derives ok, excluded and refused from the
  MG-909 listing (code None, 1, or non-zero with no envelope = excluded; other non-zero = refused), as the old script.
- Override refusal: `entry.validation.override_fixed` (exit 5). MG-923 functions used only where byte-identical
  (attributeKeyMet, kLabNeutralPlan); the rest ported literally.
