# Contract: `mg_evidence entry` for E05 and E08 (MG-945)

Command shape, envelope and exits as the shared M1 contract (specs/930-mg-930-migrate-e02-to-cli/contracts/entry-e02.md):
MG-906 envelope (`--json`, schema `mg.evidence.cli/1`); exits 0 done, 2 usage, 3 io, 5 validation, 7 refused.

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E05\|E08` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry Exx --run DIR [--test-overrides FILE]` | the entry's result object (as result.json) plus its run files | 0 (any outcome), 2, 3, 5 (malformed steps.json, unknown override, missing required key, E05 rule applying to no song), 7 (recorded-input refusal, overrides in registered mode) |
| `entry step` | `--entry E05 --step items --root DIR --run DIR [--test-overrides FILE]` | `<run>/items/*.mgl`, `<run>/items-plan.json` | as analyze |
| `entry step` | `--entry E08 --step calibration-scripts --run DIR [--test-overrides FILE]` | `<run>/calibration-scripts.json` | as analyze |
| `entry step` | `--entry E08 --step history-scripts --run DIR [--test-overrides FILE]` | `<run>/history-scripts.json` {median_s, n, calibration_complete, histories [{id, seed, song, steps, stop_at, op, moment_s}]} | as analyze |

Refusal codes: `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing`,
`recorded.hash_mismatch` (in that order), `entry.refused.overrides_registered`. A missing required key gives exit 5
with `entry.validation.missing_key` naming the key and the recorded file. E05's generator raise (a class that applies
to no song) gives exit 5 with `entry.validation.class_not_applicable` naming the class: a technical failure of the run,
as the old RuntimeError (condition 5).

## Run files written (byte-identical to the old scripts)

| entry | files |
|---|---|
| E05 | items/*.mgl (from `step items`), items.json, per-class.json, result.json |
| E08 | histories.json, result.json |

## steps.json additions (schema mg.entry.steps/1)

- E05: `inputs.items_plan_sha256`, `items` [{id, lint_call, apply_call or null}].
- E08: `import` [{history, attempt}], `calibration` [{k, calls: [{call, op, step, timeout}]}], `histories` [{id,
  calls: [{call, role, op, step, timeout}]}] with role in import, info, branch_create, step, accept_show, stop,
  reopen, readback, head; `clock` [float, ...] in reading order; `sleeps` count per recovery (for the record only).

## Keys read from studio output (condition 9 list; condition 10 class from the emitter)

The implementing agent confirms each src file:line at the merge-base and fills the census in the report. R = required
(exit 5 when missing), O = optional (old default kept).

| entry | call | keys | class |
|---|---|---|---|
| all | `--help` | `result.commands[].id` | R (src/cli/studio_catalog.cpp:172) |
| E05 | `plan lint`, `plan apply` | exit code; `error.code` | `error.code` O: written only on failure (src/cli/studio_core.cpp:962-965); old default None (lint_code None; visibility false on a non-zero exit without a code) |
| E08 | workspace import (runner setup) | exit code | R (runner record, scripts/experiments/run_experiment.py workspace_import) |
| E08 | `info`, `plan apply`, `branch merge` | envelope `revision` | R: written on every envelope, null without a branch snapshot (src/cli/studio_core.cpp:970-977); null kept (not an acceptance) |
| E08 | `info` (reopen) | exit code; `error.code` | `error.code` O (studio_core.cpp:962-965); old default None (state undetected, reason `never reopened (None)`) |
| E08 | `revision show` | `result.revision`, `result.content_hash`, `result.score_hash`, `result.parents` | R on exit 0 (src/cli/studio_branch.cpp:284-296); not read on a non-zero exit |
| E08 | `revision show --branch` (head) | exit code; `error.code` | `error.code` O (studio_core.cpp:962-965); old default None (state undetected) |

## Describe output

- E05 `constants`: SONGS, BRIEFS main-01..24, PER_CLASS 50 (overridable), P0 0.05, SEED_BASE 20261203, SEED_STRIDE
  1000, SEED_SHIFT 0 (overridable, test-only), CLASSES (18 names with labels, in order), RAW_TABLE_NOT_REPRESENTABLE
  (verbatim); `methods`: wilson, exact_binomial, binomial_mde.
- E08 `constants`: SONGS, ALL_SONGS main-01..24, OPS, N_HISTORIES 1000 (overridable), N_CALIBRATION 20 (overridable),
  STEPS 4, P0 0.01, SEED 20261203 (overridable), CAL_SEED 20262203 (overridable), RETRIES 3, RETRY_WAIT 1.0,
  CALL_TIMEOUT 120, NEEDED (5 commands), NOT_SCRIPTED (2 lines verbatim), RAW_TABLE_NOT_REPRESENTABLE (verbatim);
  `methods`: wilson, exact_binomial, binomial_mde, rule_of_three.

## Implementation wording notes (implement, 2026-12-07; no FR or SC id changes)

Reversible lead decisions taken while implementing. The FRs are unchanged; where a row above names a different shape,
the implementation is as below.

- `entry step` uses M1's shared step mode (copied verbatim from feat/mg-930-934-migration-wave1): `--entry --step
  --run --mode [--test-overrides]`, loading steps.json first, so each step list writes a preliminary steps.json
  before its first step. The root is not an argument: steps.json `root` holds the path from the run folder to the
  repository root (posix, relative).
- E05 `step items` writes `<run>/items/*.mgl` and returns the item plan ({id, class, label, song, seed, sha256, file})
  in its result; no items-plan.json file. `entry analyze` regenerates the items from the songs and checks every item
  file's sha256 instead of reading `inputs.items_plan_sha256`.
- E08 steps return their plans in the result (no calibration-scripts.json or history-scripts.json file).
  `history-scripts` replays the recorded calibration to get the medians. steps.json holds a flat `clock` list. Each
  call row carries `clock` (the index of its first reading); a recovery carries `recover_clock` and `reopen_clock`.
  `import_exit` replaces the `import` list (the workspace import is a runner setup, not a recorded studio call). There
  is no `sleeps` count. RETRY_WAIT is overridable (test use only, the old test set it to 0).
- The equivalence harness is Python (tests/evidence/entries/m6/equiv_m6.py, like M3's equiv_m3.py) instead of
  test_m6_entries.cpp, equiv.cmake and shims/. Both sides run through the runner's own Context in one process, with
  planted studios (the old tests' simulated stores), the slot's real binaries and the E08 replay of a recorded real
  run. The cases are those of T013, T014, T020 and T021.
- An unknown or malformed value the old code met with a KeyError gives exit 1 `entry.analysis_error` (a run technical
  failure, as before).
- Key table lines confirmed at the merge-base (T005): `error.code` is written at src/cli/studio_core.cpp:990-994, and
  the envelope `revision` at studio_core.cpp:999-1004 (null without a branch snapshot). `revision show` writes its
  result at src/cli/studio_branch.cpp:284-298. The catalog line studio_catalog.cpp:172 is unchanged. The lines moved,
  the classes did not.
