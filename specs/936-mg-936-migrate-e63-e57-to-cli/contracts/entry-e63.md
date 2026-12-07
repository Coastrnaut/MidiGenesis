# Contract: `mg_evidence entry` for E63 (MG-936)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E63 [--test-overrides FILE]` | constants (SEEDS, RESAMPLES, MAX_PROMPTS, E57_CHECK overridable), methods, deviations, RAW_TABLE_NOT_REPRESENTABLE | 0, 2, 5 |
| `entry analyze --entry E63 --run DIR --mode dry\|registered [--test-overrides FILE]` | writes prompts.json, derangement.json; returns the result | 0, 2, 3, 5, 7 |

Refusals as E57 (the five MG-909 recorded-input refusals, `entry.refused.overrides_registered`,
`entry.validation.override_fixed`, `entry.validation.missing_key`).

Studio calls per text-attributed prompt and seed (made by the step list, in the old order): `lab arm --arm P-text
--prompt TEXT --prompt-id ID --seed S --out NNN-S.mid --overwrite`, then (exit 0) `adherence --plan neutral.mgl --score
NNN-S.mid`; then for the E57 check (only when E57_CHECK and E57 has a recorded result of record with the seed-2026 count)
the same pair per tuning prompt at CHECK_SEED with `check-NNN.mid`. The step list never imports E57's script.

steps.json: `problem` (committed held-out hash differs or the holdout is not verified: not_estimable, no call), or
`units[]` {set, source, id, attrs (the attributes the text states), seeds[{seed, arm_call, adherence}]} and `e57`
{recorded (E57's of-record seed-2026 count or null), rows (null, or per tuning prompt {seed, arm_call, adherence, id,
attrs, full})}, `context` {root, fallback_active}. Sealed briefs appear by id and attributes only, in steps.json and in
every file the analysis writes.

## Studio keys read (strict readers, condition 10)

Every studio key the analysis reads is required: a missing key fails the analysis with exit 5
`entry.validation.missing_key`, naming the key path and the recorded file. No key is optional, because every one is
emitted unconditionally:

| call | key | emitter |
|---|---|---|
| lab arm | result.manifest.grammar | src/evolution/lab_commands.cpp:239 |
| lab arm | result.defaulted | src/evolution/lab_commands.cpp:215 |
| adherence | result.realised_key.key | src/analysis/brief_adherence.cpp:738 |
| adherence | result.score_vs_plan.tempo.actual | src/analysis/brief_adherence.cpp:705, 707 (given and not given) |
| adherence | result.score_vs_plan.metre.actual | src/analysis/brief_adherence.cpp:711, 714 (given and not given) |

A recorded call that is not ok (crash, timeout or exit 1 with no envelope) is classified by the old rules before any key
is read: crash or timeout excludes the unit, another non-zero exit is a refusal. steps.json keys are written by the step
list and are required too.

## Implementation revision (2026-12-07)

Reversible lead decisions taken at implementation (also recorded in plan.md and research.md):

1. No `entry step` subcommand. The holdout check, sealed-brief lookup, sidecar attribute rows and the E57 recorded-result read stay in the step list (they decide which calls run); the analysis moved to C++.
2. The step list makes exactly the old studio calls in the old order (the call-log check of every P and S case).
3. No `--root` option. steps.json `context.root` = `os.path.relpath(ctx.root, ctx.out_dir)`; sealed brief text is never
   written to steps.json or any run file.
4. A fixed constant in `--test-overrides` is refused with `entry.validation.override_fixed` (exit 5); registered mode
   with overrides is refused with `entry.refused.overrides_registered` (exit 7).
5. The MG-923 core functions are used where byte-identical (`analysis::attributeKeyMet` for key_met,
   `analysis::kLabNeutralPlan`); the other rules are ported literally into tools/evidence/entries/attributes_common.h.
