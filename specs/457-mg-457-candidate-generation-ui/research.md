# Research: MG-457 Candidate generation UI

Sources are registered in docs/research/sources.json and docs/research/source-register.md; the feature note is
docs/round3/research/mg-457-candidate-generation-ui.md.

## R1 Where job records live

- Decision: append-only workspace events on the task subject (`variant.job`, `variant.start`, `variant.result`).
- Rationale: MG-370/371/374 keep their durable records the same way; no schema migration; events are in the same
  store transaction model and are copied by backups. Replay of the events is the job state.
- Alternatives: new tables (rejected: migration for data that is a short ordered log); keeping jobs in memory
  (rejected: fails "persistent job").

## R2 Native engine for variants

- Decision: MG-113 `regenerateRegion` on a copy of the task's base score, the chosen tracks and the task's bars, seed =
  base + index; the exact difference (`patchBetween`) becomes an mg.role.result/1 document checked by MG-362.
- Rationale: an existing, lock-respecting, seeded engine that only replaces unlocked notes inside the region; results
  go through the same trust boundary as provider results, so the job service is engine-neutral.
- Alternatives: role specialists (bass only, own candidate format); a new generator (rejected: duplicates engines).

## R3 Threading

- Decision: split `next` (store write) / generator (pure) / `finish` (checks and store writes). The panel runs the
  generator through QtConcurrent and keeps store access on the UI thread that owns the store connection.
- Rationale: autocreator.md section 4 forbids generation work on the UI thread; Qt SQL connections are bound to their
  thread, so persistence must not move to the worker.
- Alternatives: whole job on a worker (rejected: store thread affinity); synchronous on the UI thread (rejected: rule).

## R4 Limits

- Decision: cumulative requests, tokens (unknown usage counted at the variant's worst-case estimate) and elapsed
  milliseconds over every result of the job; checked before each variant; the stop reason is recorded once per
  remaining variant as "not run (<limit>)". Requests limit applies only to provider-backed engines.
- Rationale: matches MG-369 autonomy limits and MG-485 conservative reservation; restart cannot reset a job's budget.
- Source: S820 (Qt QSpinBox: range and special value text) for showing limits in the controls: spin boxes carry the
  allowed range, and 0 is shown as "no limit" through the special value text.

## R5 Showing alternatives

- Decision: list every variant with seed, outcome and candidate, never hide refused or not-run variants.
- Rationale: S327 (Louie et al. 2020, steering tools) and S326 (AI Song Contest) report that musicians want several
  alternatives and control over generation; S622 (NN/g progress indicators) and S398 (visibility of status) support
  showing actual counts rather than invented progress.
