# Contract: `mg_evidence entry` for E57 (MG-936)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E57 [--test-overrides FILE]` | constants (RANDOM_PLANS overridable), methods, deviations | 0, 2, 5 |
| `entry analyze --entry E57 --run DIR --mode dry\|registered [--test-overrides FILE]` | writes realisations.json, comparisons.json, controls.json, x8.json; returns the result | 0, 2, 3, 5, 7 |

Refusals: the five MG-909 recorded-input refusals (`recorded.no_manifest` and `recorded.other_run` refuse the analysis
with exit 7; `recorded.hash_mismatch`, `recorded.missing`, `recorded.unlisted` make the unit a technical failure, listed
in `technical_failures`, its unit excluded with reason `recorded input <reason>`), `entry.refused.overrides_registered`
(7), `entry.validation.override_fixed` (5), `entry.validation.missing_key` (5).

Studio calls (made by the step list, in the old order): per bindable cell `snapshot --input PLAN --seed S --out
NNNNN.mid --overwrite`, then (ok and written) `adherence --plan PLAN --score NNNNN.mid`; per (prompt, seed) unit and arm
in STAND_INS order `lab arm --arm ARM --prompt TEXT --prompt-id P --seed S --out ARM-P-S.mid --overwrite [--tempo-hint T]
[--genre-hint G]` (hints for every arm but P-text), then (exit 0) `adherence --plan neutral.mgl --score ARM-P-S.mid`; per
random seed and attempt `reproduce --mgl random-S-NNNN.mgl --seed S`, then (exit 0) `snapshot`, then (ok) `adherence
--plan neutral.mgl`. The random plans are drawn by the step list (`random_plan`, input preparation, PyRandom
"E57-random-SEED"). No provider call.

steps.json: `missing` (absent sources: not_estimable, no call), or `attrs` (the tuning sidecar rows), `cells[]` {id, arm,
provider, label, prompt, seed, grade, status, reason, snapshot call, written, adherence call}, `standins[]` {prompt,
seed, arm, arm_call, adherence call}, `random` {seed: {attempts, kept: [adherence calls]}}, `context` {root, dry_run}.

## Studio keys read (strict readers, condition 10)

Every studio key the analysis reads is required: a missing key fails the analysis with exit 5
`entry.validation.missing_key`, naming the key path and the recorded file. No key is optional, because every one is
emitted unconditionally:

| call | key | emitter |
|---|---|---|
| lab arm | result.constraint_set.key, .genre (null when not parsed) | src/evolution/lab_commands.cpp:214 (constraintSetJson, :51, :53) |
| lab arm | result.manifest.grammar | src/evolution/lab_commands.cpp:239 |
| adherence | result.realised_key.key | src/analysis/brief_adherence.cpp:738 |
| adherence | result.score_vs_plan.tempo.actual | src/analysis/brief_adherence.cpp:705, 707 (given and not given) |
| adherence | result.score_vs_plan.metre.actual | src/analysis/brief_adherence.cpp:711, 714 (given and not given) |
| snapshot, reproduce | exit code only (and the written file for snapshot) | - |

A recorded call that is not ok (crash, timeout or exit 1 with no envelope) is classified by the old rules before any key
is read: crash or timeout excludes the unit, another non-zero exit is a refusal. steps.json keys are written by the step
list and are required too.

## Implementation revision (2026-12-07)

Reversible lead decisions taken at implementation (also recorded in plan.md and research.md):

1. No `entry step` subcommand. E57's random plans stay in the step list (`random_plan`), as do the corpus.py loader and the source check; the analysis moved to C++.
2. The step list makes exactly the old studio calls in the old order (the call-log check of every P and S case).
3. No `--root` option. steps.json `context.root` = `os.path.relpath(ctx.root, ctx.out_dir)`; sealed brief text is never
   written to steps.json or any run file.
4. A fixed constant in `--test-overrides` is refused with `entry.validation.override_fixed` (exit 5); registered mode
   with overrides is refused with `entry.refused.overrides_registered` (exit 7).
5. The MG-923 core functions are used where byte-identical (`analysis::attributeKeyMet` for key_met,
   `analysis::kLabNeutralPlan`); the other rules are ported literally into tools/evidence/entries/attributes_common.h.
